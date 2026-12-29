/*
 * @DFAN_ENGINE_API      1
 * @DFAN_ENGINE_NAME     FLC
 * @DFAN_ENGINE_DESC     FLC Takagi-Sugeno incremental 5x5 w/ 8 params + SB + Purge
 * @DFAN_ENGINE_STEP     dfan_flc_passo
 * @DFAN_ENGINE_FLAGS    DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND
 * @DFAN_ENGINE_PRIO     195
 * @DFAN_ENGINE_REQUIRES dfan_p8_base.h
 * @DFAN_ENGINE_P8_META  dfan_flc_p8_meta
 * @DFAN_ALVO_BIAS       0.00
 */
#ifndef DFAN_ENGINE_FLC_H
#define DFAN_ENGINE_FLC_H

#include "dfan_p8_base.h"

#define DFLC_M_INC   0x01U
#define DFLC_M_VEL   0x02U
#define DFLC_M_MIO   0x04U
#define DFLC_M_SB    0x08U
#define DFLC_M_VETO  0x10U

static const dfan_p8_meta_t dfan_flc_p8_meta = {
    DFAN_UI_TXT("FLC &mdash; Fuzzy Logic Control"),
    0,      /* Ajuste de Alvo padrao: 0.00 C */
    0x1FU,  /* Modulos padrao: Incremental | Vel (dT) | Miolo | SB | Veto Desc */
    5U,
    3U,     /* separador '|' apos Miolo */
    { DFAN_UI_TXT("Incremental"), DFAN_UI_TXT("Vel (dT)"), DFAN_UI_TXT("Core"), DFAN_UI_TXT("SB"), DFAN_UI_TXT("Drop Veto"), (const char *)0, (const char *)0 },
    DFAN_UI_TXT("Link gains (Gain Up -&gt; Gain Down)"),
    {
        { DFAN_UI_TXT("Err Scale"),  DFAN_UI_TXT("&deg;C"), 250,  75, 600, 25, 100 },
        { DFAN_UI_TXT("Vel Scale"),  DFAN_UI_TXT("C/m"),    300, 100, 800, 25, 100 },
        { DFAN_UI_TXT("Gain Up"),    DFAN_UI_TXT("P/s"),    120,  20, 400, 10, 100 },
        { DFAN_UI_TXT("Gain Down"),  DFAN_UI_TXT("P/s"),     40,   5, 250,  5, 100 },
        { DFAN_UI_TXT("Core Soft"),  DFAN_UI_TXT("%"),       45,   0,  80,  5,   1 },
        { DFAN_UI_TXT("Vel Window"), DFAN_UI_TXT("s"),       12,   4,  20,  1,   1 },
        { DFAN_UI_TXT("Hysteresis"), DFAN_UI_TXT("PWM"),     75,  55, 200,  5, 100 },
        { DFAN_UI_TXT("Drop Veto"),  DFAN_UI_TXT("C/m"),     20,   0, 150,  5, 100 }
    }
};

/* Matriz Takagi-Sugeno ordem 0: Linhas=Erro [MF,FR,OK,QT,MQ], Colunas=Vel [CR,CA,ES,SU,SR] */
static const double DFLC_M5X5[5][5] = {
    { -1.00, -0.75, -0.50, -0.15,  0.00 },
    { -0.75, -0.45, -0.25,  0.00,  0.15 },
    { -0.35, -0.15,  0.00,  0.20,  0.55 },
    { -0.10,  0.10,  0.35,  0.65,  0.90 },
    {  0.15,  0.40,  0.75,  0.95,  1.00 }
};

static int dfan_flc_passo(dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                          const sdut_tabela_t *dut, const dfan_step_in_t *in,
                          int *fez_reset_o) {
    dfan_p8_cfg_t cfg;
    unsigned char mods;
    int    use_inc, use_vel, use_mio, use_sb, use_veto;
    double e_sc, v_sc, g_up, g_dn, soft, hyst, veto_v, bias;
    int    win_s;
    double tc, tr, sb_c, a_xmb, ac_req, ar_req, dt_ctrl;
    int    pwm_hw, em_jogo, p_anc, prg_ret = 0;
    double vc = 0.0, vr = 0.0, ec, er, e_dom, v_dom;
    double en, vn, ue, uv, fe, fv, we0, we1, wv0, wv1;
    double du_norm, du_abs, du_pwm, u_cmd, diff;
    int    ie, iv, target_pwm, veto_dn = 0, fast_u = 0, slew_on = 0;

    if (fez_reset_o) *fez_reset_o = 0;
    dfan_p8_cfg_load(&dfan_flc_p8_meta, &cfg);
    mods     = cfg.mods;
    use_inc  = (mods & DFLC_M_INC)  ? 1 : 0;
    use_vel  = (mods & DFLC_M_VEL)  ? 1 : 0;
    use_mio  = (mods & DFLC_M_MIO)  ? 1 : 0;
    use_sb   = (mods & DFLC_M_SB)   ? 1 : 0;
    use_veto = (mods & DFLC_M_VETO) ? 1 : 0;

    e_sc   = (double)cfg.p[0] * 0.01;
    v_sc   = (double)cfg.p[1] * 0.01;
    g_up   = (double)cfg.p[2] * 0.01;
    g_dn   = (double)cfg.p[3] * 0.01;
    soft   = use_mio ? ((double)cfg.p[4] * 0.01) : 0.0;
    win_s  = (int)cfg.p[5];
    hyst   = (double)cfg.p[6] * 0.01;
    if (hyst < 0.55) hyst = 0.55;
    veto_v = (double)cfg.p[7] * 0.01;
    bias   = (double)cfg.bias_c100 * 0.01;

    tc      = in->tc;
    tr      = in->tr;
    sb_c    = in->sb_c;
    pwm_hw  = in->pwm_hw;
    a_xmb   = in->a_xmb;
    em_jogo = in->em_jogo;
    ac_req  = (em_jogo ? in->a_cell : a_xmb) + bias;
    ar_req  = (em_jogo ? in->a_rsx  : a_xmb) + bias;
    dt_ctrl = dkiss_clamp_d((in->dt_ms > 0U) ? ((double)in->dt_ms / 1000.0) : 1.0, 0.5, 1.5);
    p_anc   = dfan_p8_anc_pwm(dut, st->fanmin, st->fanmax);

    dfan_p8_glitch_guard(st, in->dt_ms, &tc, &tr);

    if (tc >= DKISS_EMERG_C || tr >= DKISS_EMERG_C) {
        if (pg && pg->ativo) dfan_purge_cancela(pg);
        st->pwm_cur    = st->fanmax;
        st->dir        = 1;
        st->mot        = 'S';
        st->tel_a1_eff = ac_req;
        st->tel_a2_eff = ar_req;
        ec = tc - ac_req; er = tr - ar_req;
        st->tel_e      = (ec >= er) ? ec : er;
        st->tel_flags  = 9U;
        return st->pwm_cur;
    }

    if (dfan_p8_purge_passo(st, pg, in, tc, tr, bias, p_anc, use_sb, &pwm_hw, &prg_ret, fez_reset_o)) {
        return prg_ret;
    }

    if (!st->init) {
        int p_ini = dkiss_clamp_i(pwm_hw, st->fanmin, st->fanmax);
        st->init   = 1;
        st->tc_f   = tc;
        st->tr_f   = tr;
        st->ac_eff = ac_req;
        st->ar_eff = ar_req;
        st->h_idx  = 0;
        st->h_cnt  = 0;
        st->aux_i[0] = 0;
        st->aux_d[1] = (sb_c >= 20.0) ? sb_c : 0.0;
        st->aux_d[2] = st->aux_d[1];
        if (use_sb && sb_c >= 20.0 && !st->sb_boot_ok) {
            p_ini = dfan_p8_sb_boot(st, sb_c, a_xmb + bias, p_anc, p_ini);
        }
        st->pwm_cur  = p_ini;
        st->aux_d[0] = (double)p_ini;
    } else {
        if (dfan_p8_sync_hw_t(st, pwm_hw, tc, tr)) {
            st->aux_d[0] = (double)st->pwm_cur;
            st->aux_d[2] = st->aux_d[1];
        }
        st->tc_f += 0.35 * (tc - st->tc_f);
        st->tr_f += 0.35 * (tr - st->tr_f);
        if (use_sb && sb_c >= 20.0) {
            if (st->aux_d[1] < 20.0) {
                st->aux_d[1] = sb_c;
                st->aux_d[2] = sb_c;
            } else {
                st->aux_d[1] += 0.05 * (sb_c - st->aux_d[1]);
            }
        }
        if (ac_req < st->ac_eff) {
            st->ac_eff = (st->ac_eff - DKISS_ALVO_SLEW > ac_req) ? (st->ac_eff - DKISS_ALVO_SLEW) : ac_req;
            slew_on = 1;
        } else {
            st->ac_eff = ac_req;
        }
        if (ar_req < st->ar_eff) {
            st->ar_eff = (st->ar_eff - DKISS_ALVO_SLEW > ar_req) ? (st->ar_eff - DKISS_ALVO_SLEW) : ar_req;
            slew_on = 1;
        } else {
            st->ar_eff = ar_req;
        }
    }

    dfan_p8_ring_push(st, win_s, 3, st->tc_f, st->tr_f, &vc, &vr);

    ec    = st->tc_f - st->ac_eff;
    er    = st->tr_f - st->ar_eff;
    e_dom = (ec >= er) ? ec : er;
    v_dom = (ec >= er) ? vc : vr;

    en = dkiss_clamp_d(e_dom / e_sc, -1.0, 1.0);
    vn = use_vel ? dkiss_clamp_d(v_dom / v_sc, -1.0, 1.0) : 0.0;

    ue = (en + 1.0) * 2.0;
    ie = (int)ue;
    if (ie < 0) ie = 0;
    if (ie > 3) ie = 3;
    fe  = ue - (double)ie;
    we0 = 1.0 - fe;
    we1 = fe;

    uv = (vn + 1.0) * 2.0;
    iv = (int)uv;
    if (iv < 0) iv = 0;
    if (iv > 3) iv = 3;
    fv  = uv - (double)iv;
    wv0 = 1.0 - fv;
    wv1 = fv;

    du_norm = (we0 * wv0 * DFLC_M5X5[ie][iv])
            + (we0 * wv1 * DFLC_M5X5[ie][iv + 1])
            + (we1 * wv0 * DFLC_M5X5[ie + 1][iv])
            + (we1 * wv1 * DFLC_M5X5[ie + 1][iv + 1]);

    du_abs  = (du_norm < 0.0) ? -du_norm : du_norm;
    du_norm = du_norm * (1.0 - soft * (1.0 - du_abs));
    if (e_dom >= -0.30 && e_dom <= 0.15 && v_dom > -0.50 && v_dom < 0.50) {
        du_norm = 0.0;
    }

    if (use_veto && ((ec > -3.0 && vc > veto_v) || (er > -3.0 && vr > veto_v) ||
                     vc > 1.50 || vr > 1.50)) veto_dn = 1;
    fast_u = (tc > st->ac_eff + in->tol || tr > st->ar_eff + in->tol) ? 1 : 0;

    if (e_dom <= -2.0 && st->aux_i[0] > 2) st->aux_i[0] = 2;
    if (st->aux_i[0] > 0) st->aux_i[0]--;

    if (use_inc) {
        double sb_hot = 0.0, g_up_eff = g_up, g_dn_eff = g_dn, du_sb = 0.0;
        if (use_sb && st->aux_d[1] >= 20.0) {
            sb_hot   = dkiss_clamp_d((st->aux_d[1] - (a_xmb - 15.0)) / 6.0, 0.0, 1.0);
            g_up_eff = g_up * (1.0 + 0.25 * sb_hot);
            g_dn_eff = g_dn * (1.0 - 0.15 * sb_hot);
            if (st->aux_d[2] >= 20.0) {
                du_sb = dkiss_clamp_d((st->aux_d[1] - st->aux_d[2]) * 0.35, -0.25, 0.25);
                if (du_sb < 0.0 && (veto_dn || e_dom > 0.0)) du_sb = 0.0;
            }
            st->aux_d[2] = st->aux_d[1];
        }
        if (du_norm >= 0.0) {
            du_pwm = du_norm * g_up_eff * dt_ctrl;
        } else if (veto_dn) {
            du_pwm = 0.0;
        } else {
            du_pwm = du_norm * g_dn_eff * dt_ctrl;
        }
        st->aux_d[0] = dkiss_clamp_d(st->aux_d[0] + du_pwm + du_sb, (double)st->fanmin, (double)st->fanmax);
        if (du_pwm < 0.0 && (e_dom > 0.0 || st->aux_i[0] > 0)) {
            double dn_fl = (double)st->pwm_cur - hyst;
            if (dn_fl < (double)st->fanmin) dn_fl = (double)st->fanmin;
            if (st->aux_d[0] < dn_fl) st->aux_d[0] = dn_fl;
        }
        u_cmd = st->aux_d[0];
    } else {
        double span  = 25.0 * g_up;
        double u_tgt = dkiss_clamp_d((double)p_anc + du_norm * span, (double)st->fanmin, (double)st->fanmax);
        double a_dir = (u_tgt >= st->aux_d[0]) ? (fast_u ? 0.45 : 0.25) : 0.10;
        st->aux_d[0] = dkiss_clamp_d(st->aux_d[0] + a_dir * (u_tgt - st->aux_d[0]),
                                     (double)st->fanmin, (double)st->fanmax);
        u_cmd = st->aux_d[0];
    }

    diff = u_cmd - (double)st->pwm_cur;
    target_pwm = st->pwm_cur;
    st->dir = 0; st->mot = 'M';

    if (diff >= hyst) {
        int max_up = fast_u ? 3 : 1;
        target_pwm = dkiss_clamp_i(dkiss_round_i(u_cmd), st->fanmin, st->fanmax);
        if (target_pwm <= st->pwm_cur) target_pwm = st->pwm_cur + 1;
        if (target_pwm > st->pwm_cur + max_up) target_pwm = st->pwm_cur + max_up;
        st->aux_i[0] = 5;
        st->dir = 1; st->mot = 'S';
    } else if (diff <= -hyst && !veto_dn && e_dom <= 0.0 && st->aux_i[0] == 0) {
        target_pwm = st->pwm_cur - 1;
        st->aux_i[0] = (e_dom <= -2.0) ? 2 : 5;
        st->dir = -1; st->mot = 'D';
    }

    st->pwm_cur = dkiss_clamp_i(target_pwm, st->fanmin, st->fanmax);
    dkiss_xmb_eq_atualiza(st, tc, tr, a_xmb, vc, vr, em_jogo);

    ec = tc - st->ac_eff; er = tr - st->ar_eff;
    st->tel_a1_eff = st->ac_eff;
    st->tel_a2_eff = st->ar_eff;
    st->tel_e      = (ec >= er) ? ec : er;
    st->tel_vc_cpm = vc;
    st->tel_vr_cpm = vr;
    st->tel_c_dn   = st->ac_eff - (e_sc * 0.5);
    st->tel_c_up   = st->ac_eff + (e_sc * 0.5);
    st->tel_u_raw  = u_cmd;
    st->tel_flags  = ((st->dir > 0) ? 1U : 0U) | ((st->dir < 0) ? 2U : 0U)
                   | (veto_dn ? 4U : 0U) | (fast_u ? 8U : 0U)
                   | (st->sb_boot_ok ? 16U : 0U) | (slew_on ? 32U : 0U);
    return st->pwm_cur;
}

#endif /* DFAN_ENGINE_FLC_H */
