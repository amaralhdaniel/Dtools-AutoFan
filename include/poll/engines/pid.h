/*
 * @DFAN_ENGINE_API      1
 * @DFAN_ENGINE_NAME     PID
 * @DFAN_ENGINE_DESC     Modular PID (P/PI/PD/PID/PI+x3) w/ 8 params + SB + Purge
 * @DFAN_ENGINE_STEP     dfan_pid_passo
 * @DFAN_ENGINE_FLAGS    DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND
 * @DFAN_ENGINE_PRIO     200
 * @DFAN_ENGINE_REQUIRES dfan_p8_base.h
 * @DFAN_ENGINE_P8_META  dfan_pid_p8_meta
 * @DFAN_ALVO_BIAS       0.00
 */
#ifndef DFAN_ENGINE_PID_H
#define DFAN_ENGINE_PID_H

#include "dfan_p8_base.h"

#define DPID_M_P    0x01U
#define DPID_M_I    0x02U
#define DPID_M_D    0x04U
#define DPID_M_X3   0x08U
#define DPID_M_SB   0x10U
#define DPID_M_DUT  0x20U
#define DPID_M_VETO 0x40U

static const dfan_p8_meta_t dfan_pid_p8_meta = {
    DFAN_UI_TXT("PID &mdash; Proportional Integral Derivative"),
    0,      /* Ajuste de Alvo padrao: 0.00 C */
    0x7BU,  /* Modulos padrao: P | I | x3 | SB | Ancora DUT | Veto Desc (perfil P50) */
    7U,
    4U,     /* separador '|' apos x3 */
    { DFAN_UI_TXT("P"), DFAN_UI_TXT("I"), DFAN_UI_TXT("D"), DFAN_UI_TXT("x&sup3;"), DFAN_UI_TXT("SB"), DFAN_UI_TXT("DUT Anchor"), DFAN_UI_TXT("Drop Veto") },
    DFAN_UI_TXT("Link ratio (Kp -&gt; Ki Up / Ki Down)"),
    {
        { DFAN_UI_TXT("Kp"),            DFAN_UI_TXT("P/C"),   400,   0, 1200, 10, 100 },
        { DFAN_UI_TXT("Ki Up"),         DFAN_UI_TXT("P/Cs"),   28,   0,  150,  1, 100 },
        { DFAN_UI_TXT("Ki Down"),       DFAN_UI_TXT("P/Cs"),   18,   0,  150,  1, 100 },
        { DFAN_UI_TXT("Kd / Kx&sup3;"), DFAN_UI_TXT("x3"),    220,   0,  500,  5, 100 },
        { DFAN_UI_TXT("EMA"),           DFAN_UI_TXT("%"),      45,  10,  100,  5,   1 },
        { DFAN_UI_TXT("Deadband"),      DFAN_UI_TXT("&deg;C"), 25,   0,  150,  5, 100 },
        { DFAN_UI_TXT("Hysteresis"),    DFAN_UI_TXT("PWM"),    75,  55,  200,  5, 100 },
        { DFAN_UI_TXT("Drop Delay"),    DFAN_UI_TXT("s"),       5,   0,   30,  1,   1 }
    }
};

static double dpid_freio_x3_chip(double err_c, double vel_cpm, double k_brk, double db) {
    double delta_t, v_ideal, x_norm, w_x3, v_exc;
    if (err_c >= -db) {
        if (vel_cpm > 0.60) return dkiss_clamp_d(k_brk * (vel_cpm - 0.60), 0.0, 8.0);
        return 0.0;
    }
    delta_t = -err_c;
    if (delta_t >= 3.00) return 0.0;
    v_ideal = 0.35 + 1.50 * delta_t;
    if (vel_cpm <= v_ideal) return 0.0;
    x_norm = dkiss_clamp_d((3.00 - delta_t) / 2.75, 0.0, 1.0);
    w_x3   = x_norm * x_norm * x_norm;
    v_exc  = vel_cpm - v_ideal;
    return dkiss_clamp_d(k_brk * w_x3 * v_exc, 0.0, 8.0);
}

static int dfan_pid_passo(dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                          const sdut_tabela_t *dut, const dfan_step_in_t *in,
                          int *fez_reset_o) {
    dfan_p8_cfg_t cfg;
    unsigned char mods;
    int    use_p, use_i, use_d, use_x3, use_sb, use_dut, use_veto;
    double kp, ki_up, ki_dn, k_dx3, alpha, db, hyst, bias;
    int    ret_dn;
    double tc, tr, sb_c, a_cell, a_rsx, a_xmb, tol, tol_eff;
    double ac_req, ar_req, dt_ctrl;
    int    pwm_hw, em_jogo, p_anc, prg_ret = 0;
    double vc = 0.0, vr = 0.0, ec, er;
    int    recem_init = 0, slew_on = 0, fast_u = 0;

    if (fez_reset_o) *fez_reset_o = 0;
    dfan_p8_cfg_load(&dfan_pid_p8_meta, &cfg);
    mods     = cfg.mods;
    use_p    = (mods & DPID_M_P)    ? 1 : 0;
    use_i    = (mods & DPID_M_I)    ? 1 : 0;
    use_d    = (mods & DPID_M_D)    ? 1 : 0;
    use_x3   = (mods & DPID_M_X3)   ? 1 : 0;
    use_sb   = (mods & DPID_M_SB)   ? 1 : 0;
    use_dut  = (mods & DPID_M_DUT)  ? 1 : 0;
    use_veto = (mods & DPID_M_VETO) ? 1 : 0;

    kp     = (double)cfg.p[0] * 0.01;
    ki_up  = (double)cfg.p[1] * 0.01;
    ki_dn  = (double)cfg.p[2] * 0.01;
    k_dx3  = (double)cfg.p[3] * 0.01;
    alpha  = (double)cfg.p[4] * 0.01;
    db     = (double)cfg.p[5] * 0.01;
    hyst   = (double)cfg.p[6] * 0.01;
    if (hyst < 0.55) hyst = 0.55;
    ret_dn = (int)cfg.p[7];
    bias   = (double)cfg.bias_c100 * 0.01;

    tc      = in->tc;
    tr      = in->tr;
    sb_c    = in->sb_c;
    pwm_hw  = in->pwm_hw;
    a_cell  = in->a_cell;
    a_rsx   = in->a_rsx;
    a_xmb   = in->a_xmb;
    tol     = in->tol;
    tol_eff = (tol >= 0.5) ? tol : 0.5;
    em_jogo = in->em_jogo;
    ac_req  = (em_jogo ? a_cell : a_xmb) + bias;
    ar_req  = (em_jogo ? a_rsx  : a_xmb) + bias;
    dt_ctrl = dkiss_clamp_d((in->dt_ms > 0U) ? ((double)in->dt_ms / 1000.0) : 1.0, 0.5, 1.5);
    p_anc   = dfan_p8_anc_pwm(dut, st->fanmin, st->fanmax);

    /* 0. Protecao anti-glitch de 1 tick antes de emergencia e Purge */
    dfan_p8_glitch_guard(st, in->dt_ms, &tc, &tr);

    /* 1. Emergencia dura (81,50 C) */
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

    /* 2. Camada Purge blindada (bias + boot quente XMB livre + saida XMB limpa) */
    if (dfan_p8_purge_passo(st, pg, in, tc, tr, bias, p_anc, use_sb, &pwm_hw, &prg_ret, fez_reset_o)) {
        return prg_ret;
    }

    /* 3. Inicializacao e filtragem EMA */
    if (!st->init) {
        int p_ini = dkiss_clamp_i(pwm_hw, st->fanmin, st->fanmax);
        recem_init   = 1;
        st->init     = 1;
        st->tc_f     = tc;
        st->tr_f     = tr;
        st->ac_eff   = ac_req;
        st->ar_eff   = ar_req;
        st->cnt_up   = 0;
        st->cnt_dn   = 0;
        st->h_idx    = 0;
        st->h_cnt    = 0;
        st->aux_i[0] = 0;
        st->aux_i[1] = em_jogo;
        st->aux_i[2] = use_x3;
        st->aux_i[3] = (sb_c >= 20.0) ? 1 : 0;
        st->aux_d[1] = st->tc_f;
        st->aux_d[2] = st->tr_f;
        st->aux_d[3] = 0.0;
        st->aux_d[5] = (sb_c >= 20.0) ? sb_c : 0.0;
        st->aux_d[6] = 0.0;
        if (use_sb && sb_c >= 20.0 && !st->sb_boot_ok) {
            p_ini = dfan_p8_sb_boot(st, sb_c, a_xmb + bias, p_anc, p_ini);
        }
        st->pwm_cur  = p_ini;
        st->aux_d[4] = (double)p_ini;
    } else {
        /* Sincroniza se o hardware divergiu (clamp 166 pos-emergencia, 15s in-game, piso) */
        if (dfan_p8_sync_hw_t(st, pwm_hw, tc, tr)) {
            recem_init   = 1;
            st->aux_d[4] = (double)st->pwm_cur;
        }
        /* Se o usuario alternou x3 <-> D ao vivo, realinha integrador e anel sem salto */
        if (st->aux_i[2] != use_x3) {
            st->aux_i[2] = use_x3;
            st->h_idx    = 0;
            st->h_cnt    = 0;
            recem_init   = 1;
        }
        if (alpha >= 0.995) {
            st->tc_f = tc;
            st->tr_f = tr;
        } else {
            double ac_a = alpha;
            double ar_a = alpha;
            if (use_d && !use_x3 && use_veto) {
                if (tc < st->tc_f) ac_a = alpha * 0.40;
                if (tr < st->tr_f) ar_a = alpha * 0.40;
            }
            st->tc_f += ac_a * (tc - st->tc_f);
            st->tr_f += ar_a * (tr - st->tr_f);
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
        if (use_sb && sb_c >= 20.0) {
            if (st->aux_d[5] < 20.0) {
                st->aux_d[5] = sb_c;
            } else {
                st->aux_d[5] += 0.05 * (sb_c - st->aux_d[5]);
            }
        }
    }

    /* 4. Anel de velocidade blindado (12 s em modo x3, 25 s em modo classico) */
    dfan_p8_ring_push(st, use_x3 ? 12 : DKISS_TREND_WIN, use_x3 ? 4 : 3,
                      st->tc_f, st->tr_f, &vc, &vr);

    /* 5. Nucleo de controle (P / PI / PD / PID / PI+x3) */
    {
        int    p_cur = st->pwm_cur;
        int    p_new = p_cur;
        double ec_f  = st->tc_f - st->ac_eff;
        double er_f  = st->tr_f - st->ar_eff;
        double e_dom = (ec_f >= er_f) ? ec_f : er_f;
        double v_dom = (ec_f >= er_f) ? vc : vr;
        double u_ff  = 0.0, u_p = 0.0, u_d = 0.0, u_brk = 0.0, u_raw, u_cmd, diff;
        int    veto_dn = 0, em_deadband = 0;

        if (use_d && !use_x3) {
            double kd_sec   = k_dx3 * 60.0;
            double dtc_s    = (st->tc_f - st->aux_d[1]) / dt_ctrl;
            double dtr_s    = (st->tr_f - st->aux_d[2]) / dt_ctrl;
            double rate_dom = (ec_f >= er_f) ? dtc_s : dtr_s;
            double df_a     = use_veto ? 0.18 : 0.25;
            if (ec_f > -1.5 && dtc_s > rate_dom) rate_dom = dtc_s;
            if (er_f > -1.5 && dtr_s > rate_dom) rate_dom = dtr_s;
            st->aux_d[3] = st->aux_d[3] + df_a * (rate_dom - st->aux_d[3]);
            u_d = dkiss_clamp_d(kd_sec * st->aux_d[3], -6.0, 14.0);
        }
        st->aux_d[1] = st->tc_f;
        st->aux_d[2] = st->tr_f;

        if (use_x3) {
            double brk_c = dpid_freio_x3_chip(ec_f, vc, k_dx3, db);
            double brk_r = dpid_freio_x3_chip(er_f, vr, k_dx3, db);
            double sb_f  = (st->aux_d[5] >= 20.0) ? st->aux_d[5] : sb_c;
            u_brk = (brk_c >= brk_r) ? brk_c : brk_r;
            u_ff  = (double)st->fanmin;
            if (use_sb && sb_f >= 20.0) {
                double u_sb = dkiss_clamp_d((sb_f - (a_xmb - 30.0)) / 22.0, 0.0, 1.0);
                u_ff = (double)st->fanmin + 0.30 * (double)(p_anc - st->fanmin) * u_sb;
            }
        } else {
            double sb_ff = 0.0;
            if (use_sb && !use_veto && st->aux_d[5] >= 20.0) {
                double sb_k = use_i ? 0.40 : 0.45;
                sb_ff = dkiss_clamp_d((st->aux_d[5] - (a_xmb - 19.0)) * sb_k, -6.0, 10.0);
            }
            if (!recem_init && use_i) {
                double d_sb = sb_ff - st->aux_d[6];
                if (d_sb > 0.25 || d_sb < -0.25) {
                    st->aux_d[0] = dkiss_clamp_d(st->aux_d[0] - d_sb,
                                                 (double)st->fanmin - 16.0, (double)st->fanmax);
                }
            }
            st->aux_d[6] = sb_ff;
            u_ff = (use_i ? 0.0 : (use_dut ? (double)p_anc : (double)st->fanmin)) + sb_ff;
        }

        if (use_veto) {
            if (use_x3) {
                int vc_v = (ec_f > -3.00 && vc > 0.45 && vc > 1.50 * ((ec_f < 0.0) ? (-ec_f) : 0.0) * 0.55) ? 1 : 0;
                int vr_v = (er_f > -3.00 && vr > 0.45 && vr > 1.50 * ((er_f < 0.0) ? (-er_f) : 0.0) * 0.55) ? 1 : 0;
                veto_dn = (vc_v || vr_v) ? 1 : 0;
            } else {
                veto_dn = ((vc > DKISS_RISE_VETO_CPM && (st->tc_f + (vc - DKISS_RISE_VETO_CPM) * 6.5) >= st->ac_eff - tol_eff) ||
                           (vr > DKISS_RISE_VETO_CPM && (st->tr_f + (vr - DKISS_RISE_VETO_CPM) * 6.5) >= st->ar_eff - tol_eff)) ? 1 : 0;
            }
        }

        if (use_x3) {
            double integ = st->aux_d[0];
            int sb_tardia = (use_sb && sb_c >= 20.0 && !st->aux_i[3]) ? 1 : 0;
            if (recem_init) {
                integ = dkiss_clamp_d((double)p_cur - u_ff, (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
                st->aux_d[0] = integ;
                st->aux_d[7] = u_ff;
                st->aux_i[1] = em_jogo;
                if (sb_c >= 20.0) st->aux_i[3] = 1;
            } else if (em_jogo != st->aux_i[1] || sb_tardia) {
                /* Absorcao bumpless na troca de cena ou na chegada tardia da SB */
                integ = dkiss_clamp_d(integ + (st->aux_d[7] - u_ff), (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
                st->aux_d[0] = integ;
                st->aux_d[7] = u_ff;
                st->aux_i[1] = em_jogo;
                if (sb_tardia) st->aux_i[3] = 1;
            } else {
                if (use_i && st->aux_i[3]) {
                    double d_ff = u_ff - st->aux_d[7];
                    if (d_ff > 0.01 || d_ff < -0.01) {
                        integ = dkiss_clamp_d(integ - d_ff, (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
                    }
                    st->aux_d[7] = u_ff;
                }
            }

            if (e_dom > db) {
                double e_eff = e_dom - db;
                double kp_sc = 1.0;
                if (v_dom < -0.30) {
                    kp_sc = dkiss_clamp_d(1.0 - 0.75 * ((-0.30 - v_dom) / 1.20), 0.25, 1.0);
                }
                u_p = use_p ? (kp_sc * kp * e_eff) : 0.0;
                if (use_i && v_dom > -0.45) {
                    u_raw = u_ff + integ + u_p + u_d + u_brk;
                    if (u_raw < (double)st->fanmax) {
                        integ = dkiss_clamp_d(integ + ki_up * e_eff * dt_ctrl,
                                              (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
                    }
                }
            } else if (e_dom < -db) {
                if (u_brk <= 0.0 && !veto_dn) {
                    double e_eff   = e_dom + db;
                    double mult_dn = (v_dom <= -1.0) ? 1.80 : 1.00;
                    u_p = use_p ? (0.20 * kp * e_eff) : 0.0;
                    if (use_i) {
                        double i_fl = (double)p_cur - u_ff - hyst - 1.0;
                        if (i_fl < (double)st->fanmin - u_ff) i_fl = (double)st->fanmin - u_ff;
                        u_raw = u_ff + integ + u_p + u_d;
                        if (u_raw > (double)st->fanmin && integ > i_fl) {
                            integ = dkiss_clamp_d(integ + ki_dn * mult_dn * e_eff * dt_ctrl,
                                                  i_fl, (double)st->fanmax - u_ff);
                        }
                    }
                }
            } else {
                em_deadband = 1;
                if (u_brk <= 0.0 && use_i) {
                    integ = dkiss_clamp_d((double)p_cur - u_ff, (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
                }
            }
            if (use_i) {
                st->aux_d[0] = integ;
            } else {
                integ = use_dut ? ((double)p_anc - u_ff) : 0.0;
                st->aux_d[0] = dkiss_clamp_d((double)p_cur - u_ff, (double)st->fanmin - u_ff, (double)st->fanmax - u_ff);
            }
            u_raw = dkiss_clamp_d((em_deadband && u_brk <= 0.0 && use_i)
                                  ? (double)p_cur : (u_ff + integ + u_p + u_d + u_brk),
                                  (double)st->fanmin, (double)st->fanmax);
            if (e_dom < -db && u_brk < 1.50 && u_raw > (double)p_cur) {
                u_raw = (double)p_cur;
            }
            u_cmd = u_raw;
        } else {
            double integ = st->aux_d[0];
            u_p = use_p ? (kp * e_dom) : 0.0;
            if (recem_init) {
                if (use_i) {
                    double e_cl = (use_d && use_veto) ? dkiss_clamp_d(e_dom, -2.5, 2.5) : e_dom;
                    integ = dkiss_clamp_d((double)p_cur - (use_p ? kp * e_cl : 0.0) - u_ff - u_d,
                                          (double)st->fanmin - 16.0, (double)st->fanmax);
                } else {
                    integ = 0.0;
                }
                st->aux_d[0] = integ;
                st->aux_d[4] = (double)p_cur;
            }
            if (use_i) {
                int sat_hi, sat_lo;
                u_raw  = integ + u_p + u_d + u_ff;
                sat_hi = (u_raw >= (double)st->fanmax && e_dom > 0.0) ? 1 : 0;
                sat_lo = (u_raw <= (double)st->fanmin && e_dom < 0.0) ? 1 : 0;
                if (!sat_hi && !sat_lo && (e_dom > db || e_dom < -db)) {
                    double ki_eff = (e_dom < 0.0) ? (veto_dn ? 0.0 : ki_dn) : ki_up;
                    double i_lo = (double)st->fanmin - 16.0;
                    if (e_dom < 0.0) {
                        double i_fl = (double)p_cur - u_ff - hyst - 1.0;
                        if (i_fl > i_lo) i_lo = i_fl;
                    }
                    if (!(e_dom < 0.0 && integ <= i_lo)) {
                        integ = dkiss_clamp_d(integ + ki_eff * e_dom * dt_ctrl,
                                              i_lo, (double)st->fanmax);
                    }
                }
                st->aux_d[0] = integ;
                u_raw = dkiss_clamp_d(integ + u_p + u_d + u_ff, (double)st->fanmin, (double)st->fanmax);
            } else {
                u_raw = dkiss_clamp_d(u_ff + u_p + u_d, (double)st->fanmin, (double)st->fanmax);
            }
            fast_u = (tc > st->ac_eff + tol || tr > st->ar_eff + tol) ? 1 : 0;
            if (use_d && use_veto) {
                double au = (u_raw >= st->aux_d[4]) ? (fast_u ? 0.50 : 0.25) : 0.05;
                u_cmd = st->aux_d[4] + au * (u_raw - st->aux_d[4]);
                st->aux_d[4] = u_cmd;
            } else {
                u_cmd = u_raw;
            }
        }

        fast_u = (tc > st->ac_eff + tol || tr > st->ar_eff + tol) ? 1 : 0;
        diff   = u_cmd - (double)p_cur;
        st->dir = 0; st->mot = 'M';

        if (diff >= hyst) {
            int max_up = fast_u ? (use_d ? 4 : 3) : 1;
            int p_tgt  = dkiss_clamp_i(dkiss_round_i(u_cmd), st->fanmin, st->fanmax);
            if (p_tgt > p_cur + max_up) p_tgt = p_cur + max_up;
            if (p_tgt > p_cur) {
                p_new = p_tgt;
                st->dir = 1; st->mot = 'S';
            }
            st->aux_i[0] = 0;
        } else if (diff <= -hyst && !veto_dn && e_dom <= 0.0) {
            int req_dn = ret_dn;
            if (e_dom <= -2.0 || (use_x3 && e_dom <= -db && v_dom <= -1.0)) {
                req_dn = (ret_dn > 2) ? (ret_dn / 2) : ret_dn;
                if (req_dn < 2 && ret_dn >= 2) req_dn = 2;
            }
            st->aux_i[0]++;
            if (st->aux_i[0] >= req_dn) {
                int p_tgt = dkiss_clamp_i(dkiss_round_i(u_cmd), st->fanmin, st->fanmax);
                if (p_tgt < p_cur - 1) p_tgt = p_cur - 1;
                if (p_tgt < p_cur) {
                    p_new = p_tgt;
                    st->dir = -1; st->mot = 'D';
                }
                st->aux_i[0] = 0;
            }
        } else {
            st->aux_i[0] = 0;
        }

        st->pwm_cur    = dkiss_clamp_i(p_new, st->fanmin, st->fanmax);
        st->tel_u_raw  = u_raw;
        st->tel_a1_eff = st->ac_eff;
        st->tel_a2_eff = st->ar_eff;
        ec = tc - st->ac_eff; er = tr - st->ar_eff;
        st->tel_e      = (ec >= er) ? ec : er;
        st->tel_vc_cpm = vc;
        st->tel_vr_cpm = vr;
        st->tel_c_dn   = st->ac_eff - (use_x3 ? db : tol_eff);
        st->tel_c_up   = st->ac_eff + (use_x3 ? db : tol_eff);
        st->tel_flags  = ((st->dir > 0) ? 1U : 0U) | ((st->dir < 0) ? 2U : 0U)
                       | (veto_dn ? 4U : 0U) | (fast_u ? 8U : 0U)
                       | (st->sb_boot_ok ? 16U : 0U) | (slew_on ? 32U : 0U);
    }

    dkiss_xmb_eq_atualiza(st, tc, tr, a_xmb, vc, vr, em_jogo);
    return st->pwm_cur;
}

#endif /* DFAN_ENGINE_PID_H */
