/* @DFAN_ENGINE_HELPER - Base compartilhada das 4 engines unificadas P8 (PID, PLI, TSM, FLC)
 *
 * Fornece:
 *  - Leitura segura de dfan_p8_active_cfg com fallback nos padroes de p8_meta
 *  - Protecao anti-glitch de 1 tick (>12 C em <=2.5 s) antes de emergencia/Purge
 *  - Sincronizacao bumpless de st->pwm_cur com in->pwm_hw (pos-emergencia 166, janela 15s, piso)
 *  - Anel de velocidade blindado contra indice negativo em mudanca dinamica de janela
 *  - Ancora DUT (p_anc) e alinhamento inicial de boot via Southbridge
 *  - Camada Purge blindada (dt_ctrl [0.5..1.5] s, bias aplicado, boot quente XMB livre,
 *    rampa pesada CPU/RSX e saida limpa Jogo -> XMB sem falso aborto enquanto esfria)
 *
 * Compatibilidade: C89 e gnu99 (-Wall -Wextra -Werror), sem math.h.
 */
#ifndef DFAN_P8_BASE_H
#define DFAN_P8_BASE_H

static int dfan_p8_anc_pwm(const sdut_tabela_t *dut, int fanmin, int fanmax) {
    int i, lim;
    if (dut && dut->n_passos >= 3) {
        if (dut->p[2].duty_pwm >= MIN_FANSPEED_8BIT && dut->p[2].duty_pwm <= 85)
            return dkiss_clamp_i(dut->p[2].duty_pwm, fanmin, fanmax);
        lim = (dut->n_passos < 16) ? dut->n_passos : 16;
        for (i = 0; i < lim - 1; i++) {
            if (dut->p[i].duty_pwm >= 70 && dut->p[i].duty_pwm <= 85)
                return dkiss_clamp_i(dut->p[i].duty_pwm, fanmin, fanmax);
        }
    }
    return dkiss_clamp_i(72, fanmin, fanmax);
}

static void dfan_p8_cfg_load(const dfan_p8_meta_t *meta, dfan_p8_cfg_t *out) {
    const dfan_p8_cfg_t *src = dfan_p8_active_cfg;
    unsigned char mask;
    int i;
    if (!meta || !out) return;
    if (src && src->init) {
        for (i = 0; i < DFAN_P8_COUNT; i++) {
            out->p[i] = (short)dkiss_clamp_i((int)src->p[i],
                                             (int)meta->params[i].min_val,
                                             (int)meta->params[i].max_val);
        }
        out->bias_c100 = (short)dkiss_clamp_i((int)src->bias_c100, -400, 400);
        mask = (meta->mods_n >= 8U) ? 0xFFU : (unsigned char)((1U << meta->mods_n) - 1U);
        out->mods = (unsigned char)(src->mods & mask);
        out->lock = src->lock ? 1U : 0U;
        out->init = 1U;
    } else {
        for (i = 0; i < DFAN_P8_COUNT; i++) {
            out->p[i] = meta->params[i].def_val;
        }
        out->bias_c100 = meta->bias_def_c100;
        out->mods      = meta->mods_def;
        out->lock      = 0U;
        out->init      = 1U;
    }
}

/* Rejeita glitch isolado de 1 tick (|dT| > 12 C em <= 2.5 s ou NaN) usando aux_i[11]; 2o tick passa */
static void dfan_p8_glitch_guard(dfan_kiss_st_t *st, unsigned int dt_ms,
                                 double *tc_io, double *tr_io) {
    if (st->tc_f >= 15.0 && st->tr_f >= 15.0 && dt_ms > 0U && dt_ms <= 2500U) {
        double dc = *tc_io - st->tc_f;
        double dr = *tr_io - st->tr_f;
        int gl_c = (!(*tc_io == *tc_io) || dc > 12.0 || dc < -12.0) ? 1 : 0;
        int gl_r = (!(*tr_io == *tr_io) || dr > 12.0 || dr < -12.0) ? 1 : 0;
        if ((gl_c || gl_r) && !st->aux_i[11]) {
            if (gl_c) *tc_io = st->tc_f;
            if (gl_r) *tr_io = st->tr_f;
            st->aux_i[11] = 1;
            return;
        }
    }
    st->aux_i[11] = 0;
}

/* Sincroniza st->pwm_cur com o PWM real do hardware quando houve divergencia externa
 * (clamp 65.1% pos-emergencia, janela 15s in-game, piso dinamico ou bloqueio do guarda). */
static int dfan_p8_sync_hw(dfan_kiss_st_t *st, int pwm_hw) {
    if (st->init && pwm_hw >= MIN_FANSPEED_8BIT) {
        int p_hw = dkiss_clamp_i(pwm_hw, st->fanmin, st->fanmax);
        if (st->pwm_cur != p_hw) {
            st->pwm_cur = p_hw;
            return 1;
        }
    }
    return 0;
}

/* Anel de tendencia seguro contra indice negativo ao mudar tamanho da janela em tempo real */
static void dfan_p8_ring_push(dfan_kiss_st_t *st, int win, int min_cnt,
                              double tc_v, double tr_v,
                              double *vc_o, double *vr_o) {
    int cap = dkiss_clamp_i(win + 1, 2, DKISS_TREND_WIN + 1);
    if (min_cnt < 2) min_cnt = 2;
    if (st->h_idx < 0 || st->h_idx >= cap || st->h_cnt < 0 || st->h_cnt > cap) {
        st->h_idx = 0;
        st->h_cnt = 0;
    }
    st->hc[st->h_idx] = tc_v;
    st->hr[st->h_idx] = tr_v;
    st->h_idx = (st->h_idx + 1) % cap;
    if (st->h_cnt < cap) st->h_cnt++;
    if (st->h_cnt >= min_cnt) {
        int old_i = (st->h_idx + cap - st->h_cnt) % cap;
        double dt_h = (double)(st->h_cnt - 1);
        *vc_o = (tc_v - st->hc[old_i]) * (60.0 / dt_h);
        *vr_o = (tr_v - st->hr[old_i]) * (60.0 / dt_h);
    }
}

static int dfan_p8_sb_boot(dfan_kiss_st_t *st, double sb_c, double a_xmb,
                           int p_anc, int pwm_ini) {
    if (!st->sb_boot_ok && sb_c >= 20.0) {
        double u = dkiss_clamp_d((sb_c - (a_xmb - 34.0)) / 20.0, 0.0, 1.0);
        int p_sb;
        st->sb_boot_ok = 1;
        st->cold_scale = DKISS_COLD_SC_COLD + (DKISS_COLD_SC_WARM - DKISS_COLD_SC_COLD) * u;
        p_sb = dkiss_clamp_i(
            dkiss_round_i((double)st->fanmin + (double)(p_anc - st->fanmin) * dkiss_pow065(u)),
            st->fanmin, st->fanmax);
        if (p_sb > pwm_ini) pwm_ini = p_sb;
    }
    return dkiss_clamp_i(pwm_ini, st->fanmin, st->fanmax);
}

static int dfan_p8_purge_pwm_alvo(double folga_c, int pwm_base, int fanmin, int fanmax) {
    double p;
    int pwm;
    if (folga_c <= DKISS_PURGE_FOLGA_HOT) {
        p = (double)DKISS_PURGE_PWM_HOT;
    } else if (folga_c <= DKISS_PURGE_FOLGA_MID) {
        p = (double)DKISS_PURGE_PWM_HOT - 4.0 * (folga_c - DKISS_PURGE_FOLGA_HOT);
    } else {
        p = 78.0 - 2.0 * (folga_c - DKISS_PURGE_FOLGA_MID);
    }
    pwm = dkiss_round_i(p);
    if (pwm < DKISS_PURGE_PWM_MIN) pwm = DKISS_PURGE_PWM_MIN;
    if (pwm > DKISS_PURGE_PWM_HOT) pwm = DKISS_PURGE_PWM_HOT;
    if (pwm_base > pwm) pwm = pwm_base;
    return dkiss_clamp_i(pwm, fanmin, fanmax);
}

/* Camada Purge com alvo de folga (alvo_jogo - tmax), piso minimo 72 (28.24%),
 * rampa quente ate 80 (31.37%), catraca anti-queda e respeito aos timeouts da UI.
 * Retorna 1 se o Purge assumiu o tick (*pwm_ret_o);
 * retorna 0 se o controle normal da engine deve executar (atualizando *pwm_hw_io se houve fuga). */
static int dfan_p8_purge_passo(dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                               const dfan_step_in_t *in, double tc, double tr,
                               double bias, int p_anc, int use_sb,
                               int *pwm_hw_io, int *pwm_ret_o, int *fez_reset_o) {
    double sb_c       = in->sb_c;
    double a_cell_eff = in->a_cell + bias;
    double a_rsx_eff  = in->a_rsx  + bias;
    double a_xmb_eff  = in->a_xmb  + bias;
    double a_jogo_eff = (a_cell_eff >= a_rsx_eff) ? a_cell_eff : a_rsx_eff;
    double tol        = in->tol;
    int    em_jogo    = in->em_jogo;
    int    purge_en   = in->purge_en;
    int    to_jogo_s  = in->to_jogo_s;
    int    to_xmb_s   = in->to_xmb_s;
    unsigned int dt_ms = in->dt_ms;
    double piso       = a_xmb_eff + DKISS_PULSO_DELTA_C;
    double tmax       = (tc > tr) ? tc : tr;
    double folga_c    = a_jogo_eff - tmax;
    double ac_req     = em_jogo ? a_cell_eff : a_xmb_eff;
    double ar_req     = em_jogo ? a_rsx_eff  : a_xmb_eff;
    int    dt_i       = (dt_ms > 10000U) ? 10000 : (int)dt_ms;
    double dt_ctrl    = dkiss_clamp_d((dt_ms > 0U) ? ((double)dt_ms / 1000.0) : 1.0, 0.5, 1.5);

    if (!pg) return 0;

    if (!pg->boot_ok && use_sb && !st->sb_boot_ok && sb_c >= 20.0) {
        *pwm_hw_io  = dfan_p8_sb_boot(st, sb_c, a_xmb_eff, p_anc, *pwm_hw_io);
        st->pwm_cur = *pwm_hw_io;
    }

    if (!purge_en && pg->ativo) {
        int ret = dkiss_clamp_i(pg->pwm_retorno, st->fanmin, st->fanmax);
        dfan_purge_cancela(pg);
        dfan_kiss_reset_fresco(st, ret);
        st->tel_flags &= ~64;
        if (fez_reset_o) *fez_reset_o = 1;
        *pwm_ret_o = ret;
        return 1;
    }

    if (purge_en && ((!pg->boot_ok && !em_jogo) || (pg->ig_ant >= 0 && em_jogo != pg->ig_ant))) {
        int estava_ativo = pg->ativo;
        int boot_xmb = (!pg->boot_ok && !em_jogo) ? 1 : 0;
        int base_pwm = estava_ativo ? pg->pwm_retorno
                     : dkiss_clamp_i(st->init ? st->pwm_cur : *pwm_hw_io, st->fanmin, st->fanmax);
        int to_s = em_jogo ? to_jogo_s : to_xmb_s;
        int ja_quente = 0;
        if (to_s > 3600) to_s = 3600;
        if (em_jogo) {
            ja_quente = (tc >= 80.0 || tr >= 80.0 ||
                         tc >= a_cell_eff + 0.5 || tr >= a_rsx_eff + 0.5) ? 1 : 0;
        } else {
            double c_hi   = (in->a_cell > a_cell_eff) ? in->a_cell : a_cell_eff;
            double r_hi   = (in->a_rsx  > a_rsx_eff)  ? in->a_rsx  : a_rsx_eff;
            double teto_c = ((c_hi > a_xmb_eff) ? c_hi : a_xmb_eff) + tol;
            double teto_r = ((r_hi > a_xmb_eff) ? r_hi : a_xmb_eff) + tol;
            ja_quente = (tc >= 80.0 || tr >= 80.0 || tc > teto_c || tr > teto_r ||
                         (boot_xmb && tmax > a_xmb_eff + tol)) ? 1 : 0;
        }
        dfan_purge_cancela(pg);
        if (to_s > 0 && (em_jogo || tmax > piso) && !ja_quente) {
            int p_prg = em_jogo
                        ? dfan_p8_purge_pwm_alvo(folga_c, base_pwm, st->fanmin, st->fanmax)
                        : dkiss_clamp_i(base_pwm + DKISS_PULSO_STEPS, st->fanmin, st->fanmax);
            int p_ret = base_pwm;
            if (em_jogo && p_prg < p_anc) p_prg = dkiss_clamp_i(p_anc, st->fanmin, st->fanmax);
            if (em_jogo && p_ret < DKISS_PURGE_PWM_MIN) p_ret = dkiss_clamp_i(DKISS_PURGE_PWM_MIN, st->fanmin, st->fanmax);
            pg->pwm_retorno = p_ret;
            pg->pwm_manual  = p_prg;
            pg->rem_ms      = to_s * 1000;
            pg->ativo       = 1;
            st->aux_d[1]    = tc;
            st->aux_d[2]    = tr;
            st->aux_d[5]    = 0.0;
        } else if (estava_ativo) {
            int ret = dkiss_clamp_i(ja_quente ? pg->pwm_manual : base_pwm, st->fanmin, st->fanmax);
            int gl_sv = st->aux_i[11];
            dfan_kiss_reset_fresco(st, ret);
            st->aux_i[11] = gl_sv;
            st->tel_flags &= ~64;
            *pwm_hw_io = ret;
            if (fez_reset_o) *fez_reset_o = 1;
        }
    }
    pg->boot_ok = 1;
    pg->ig_ant  = em_jogo;

    if (!pg->ativo) return 0;

    if (st->aux_d[1] < 10.0 || st->aux_d[2] < 10.0) {
        st->aux_d[1] = tc;
        st->aux_d[2] = tr;
        st->aux_d[5] = 0.0;
    } else {
        double vc_i = (tc - st->aux_d[1]) * (60.0 / dt_ctrl);
        double vr_i = (tr - st->aux_d[2]) * (60.0 / dt_ctrl);
        double v_hi = (vc_i > vr_i) ? vc_i : vr_i;
        st->aux_d[1] = tc;
        st->aux_d[2] = tr;
        st->aux_d[5] += 0.20 * (v_hi - st->aux_d[5]);
    }

    {
        int rampa_pes = (em_jogo && ((st->aux_d[5] >= 3.0 && tmax >= a_xmb_eff - 1.0)
                                     || tc >= a_cell_eff + 0.5 || tr >= a_rsx_eff + 0.5)) ? 1 : 0;
        int em_fuga;
        if (em_jogo) {
            em_fuga = (tc >= 80.0 || tr >= 80.0 ||
                       tc > ac_req + tol || tr > ar_req + tol || rampa_pes) ? 1 : 0;
        } else {
            double c_hi   = (in->a_cell > a_cell_eff) ? in->a_cell : a_cell_eff;
            double r_hi   = (in->a_rsx  > a_rsx_eff)  ? in->a_rsx  : a_rsx_eff;
            double teto_c = ((c_hi > a_xmb_eff) ? c_hi : a_xmb_eff) + tol;
            double teto_r = ((r_hi > a_xmb_eff) ? r_hi : a_xmb_eff) + tol;
            em_fuga = (tc >= 80.0 || tr >= 80.0 ||
                       tc > teto_c || tr > teto_r ||
                       (tmax > a_xmb_eff + tol && st->aux_d[5] > 0.50)) ? 1 : 0;
        }

        if (em_fuga) {
            int hold = dkiss_clamp_i(pg->pwm_manual, st->fanmin, st->fanmax);
            int gl_sv = st->aux_i[11];
            dfan_purge_cancela(pg);
            dfan_kiss_reset_fresco(st, hold);
            st->aux_i[11] = gl_sv;
            st->tel_flags &= ~64;
            *pwm_hw_io = hold;
            if (fez_reset_o) *fez_reset_o = 1;
            return 0;
        }

        if (em_jogo && folga_c < DKISS_PURGE_FOLGA_MID) {
            int p_up = dfan_p8_purge_pwm_alvo(folga_c, pg->pwm_manual, st->fanmin, st->fanmax);
            if (p_up > pg->pwm_manual) pg->pwm_manual = p_up;
        }

        pg->rem_ms -= (dt_i > 0) ? dt_i : 1000;
        if ((!em_jogo && tmax <= piso) || pg->rem_ms <= 0) {
            int ret = dkiss_clamp_i(em_jogo ? pg->pwm_manual : pg->pwm_retorno, st->fanmin, st->fanmax);
            dfan_purge_cancela(pg);
            dfan_kiss_reset_fresco(st, ret);
            st->tel_flags &= ~64;
            if (fez_reset_o) *fez_reset_o = 1;
            *pwm_ret_o = ret;
            return 1;
        }

        dfan_kiss_obs(st, tc, tr, ac_req, ar_req, pg->pwm_manual);
        *pwm_ret_o = pg->pwm_manual;
        return 1;
    }
}

#endif /* DFAN_P8_BASE_H */
