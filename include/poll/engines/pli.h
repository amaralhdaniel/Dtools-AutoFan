/*
 * @DFAN_ENGINE_API      1
 * @DFAN_ENGINE_NAME     PLI
 * @DFAN_ENGINE_DESC     PLI 4-node relative linear curve w/ 8 params + SB + Purge
 * @DFAN_ENGINE_STEP     dfan_pli_passo
 * @DFAN_ENGINE_FLAGS    DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND
 * @DFAN_ENGINE_PRIO     185
 * @DFAN_ENGINE_REQUIRES dfan_p8_base.h
 * @DFAN_ENGINE_P8_META  dfan_pli_p8_meta
 * @DFAN_ALVO_BIAS       0.00
 */
#ifndef DFAN_ENGINE_PLI_H
#define DFAN_ENGINE_PLI_H

#include "dfan_p8_base.h"

#define DPLI_M_LIN   0x01U
#define DPLI_M_EMA   0x02U
#define DPLI_M_SB    0x04U
#define DPLI_M_VETO  0x08U
#define DPLI_M_BOOST 0x10U

static const dfan_p8_meta_t dfan_pli_p8_meta = {
    DFAN_UI_TXT("PLI &mdash; Piecewise Linear Interpolation"),
    0,      /* Ajuste de Alvo padrao: 0.00 C (afinado na Passada 2) */
    0x0FU,  /* Modulos padrao: Interp. Linear | EMA | SB | Veto Desc */
    5U,
    2U,     /* separador '|' apos EMA */
    { DFAN_UI_TXT("Linear Interp."), DFAN_UI_TXT("EMA"), DFAN_UI_TXT("SB"), DFAN_UI_TXT("Drop Veto"), DFAN_UI_TXT("Vel Boost"), (const char *)0, (const char *)0 },
    DFAN_UI_TXT("Link curve (Target PWM shifts Cool / High / Max)"),
    {
        { DFAN_UI_TXT("dT Cool"),    DFAN_UI_TXT("&deg;C"), 400, 100, 1000, 25, 100 },
        { DFAN_UI_TXT("dT High"),    DFAN_UI_TXT("&deg;C"), 225,  50,  600, 25, 100 },
        { DFAN_UI_TXT("dT Max"),     DFAN_UI_TXT("&deg;C"), 450, 150, 1200, 25, 100 },
        { DFAN_UI_TXT("PWM Cool"),   DFAN_UI_TXT("%"),       22,  20,   60,  1,   1 },
        { DFAN_UI_TXT("PWM Target"), DFAN_UI_TXT("%"),       29,  20,   70,  1,   1 },
        { DFAN_UI_TXT("PWM High"),   DFAN_UI_TXT("%"),       42,  25,   80,  1,   1 },
        { DFAN_UI_TXT("PWM Max"),    DFAN_UI_TXT("%"),       62,  30,   95,  1,   1 },
        { DFAN_UI_TXT("Drop Delay"), DFAN_UI_TXT("s"),       10,   0,   30,  1,   1 }
    }
};

static double dpli_lerp(double x, double x0, double y0, double x1, double y1) {
    double t;
    if (x1 <= x0) return y1;
    t = dkiss_clamp_d((x - x0) / (x1 - x0), 0.0, 1.0);
    return y0 + t * (y1 - y0);
}

static int dfan_pli_passo(dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                          const sdut_tabela_t *dut, const dfan_step_in_t *in,
                          int *fez_reset_o) {
    dfan_p8_cfg_t cfg;
    unsigned char mods;
    int    use_lin, use_ema, use_sb, use_veto, use_boost;
    double e0, e2, e3, y0, y1, y2, y3, bias;
    int    ret_dn, eff_ret;
    double tc, tr, sb_c, a_xmb, ac_req, ar_req, dt_ctrl;
    int    pwm_hw, em_jogo, p_anc, prg_ret = 0;
    double vc = 0.0, vr = 0.0, ec, er, e_dom, v_dom, pct, raw_pwm, diff;
    int    veto_dn = 0, fast_u = 0, slew_on = 0;

    if (fez_reset_o) *fez_reset_o = 0;
    dfan_p8_cfg_load(&dfan_pli_p8_meta, &cfg);
    mods      = cfg.mods;
    use_lin   = (mods & DPLI_M_LIN)   ? 1 : 0;
    use_ema   = (mods & DPLI_M_EMA)   ? 1 : 0;
    use_sb    = (mods & DPLI_M_SB)    ? 1 : 0;
    use_veto  = (mods & DPLI_M_VETO)  ? 1 : 0;
    use_boost = (mods & DPLI_M_BOOST) ? 1 : 0;

    e0     = -(double)cfg.p[0] * 0.01;
    e2     =  (double)cfg.p[1] * 0.01;
    e3     =  (double)cfg.p[2] * 0.01;
    y0     =  (double)cfg.p[3];
    y1     =  (double)cfg.p[4];
    y2     =  (double)cfg.p[5];
    y3     =  (double)cfg.p[6];
    ret_dn =  (int)cfg.p[7];
    bias   =  (double)cfg.bias_c100 * 0.01;

    if (e3 < e2 + 0.5) e3 = e2 + 0.5;
    if (y1 < y0) y1 = y0;
    if (y2 < y1) y2 = y1;
    if (y3 < y2) y3 = y2;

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
        st->init     = 1;
        st->tc_f     = tc;
        st->tr_f     = tr;
        st->ac_eff   = ac_req;
        st->ar_eff   = ar_req;
        st->h_idx    = 0;
        st->h_cnt    = 0;
        st->aux_i[0] = 0;
        st->aux_d[0] = (sb_c >= 20.0) ? sb_c : 0.0;
        if (use_sb && sb_c >= 20.0 && !st->sb_boot_ok) {
            p_ini = dfan_p8_sb_boot(st, sb_c, a_xmb + bias, p_anc, p_ini);
        }
        st->pwm_cur = p_ini;
        st->aux_d[1] = (double)p_ini;
        st->aux_d[2] = 0.0;
    } else {
        if (dfan_p8_sync_hw_t(st, pwm_hw, tc, tr)) {
            st->aux_d[1] = (double)st->pwm_cur;
            st->aux_d[2] = 0.0;
        }
        if (use_ema) {
            st->tc_f += DKISS_EMA_ALPHA * (tc - st->tc_f);
            st->tr_f += DKISS_EMA_ALPHA * (tr - st->tr_f);
        } else {
            st->tc_f = tc;
            st->tr_f = tr;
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
            if (st->aux_d[0] < 20.0) st->aux_d[0] = sb_c;
            else st->aux_d[0] += 0.05 * (sb_c - st->aux_d[0]);
        }
    }

    dfan_p8_ring_push(st, DKISS_TREND_WIN, 3, st->tc_f, st->tr_f, &vc, &vr);

    ec    = st->tc_f - st->ac_eff;
    er    = st->tr_f - st->ar_eff;
    e_dom = (ec >= er) ? ec : er;
    v_dom = (ec >= er) ? vc : vr;

    if (use_lin) {
        double e1_lo = -0.25;
        double e1_hi =  0.25;
        if (e1_lo < e0 + 0.25) e1_lo = e0 * 0.5;
        if (e1_hi > e2 - 0.25) e1_hi = e2 * 0.5;
        if (e_dom <= e0)         pct = y0;
        else if (e_dom <= e1_lo) pct = dpli_lerp(e_dom, e0, y0, e1_lo, y1);
        else if (e_dom <= e1_hi) pct = y1;
        else if (e_dom <= e2)    pct = dpli_lerp(e_dom, e1_hi, y1, e2, y2);
        else if (e_dom <= e3)    pct = dpli_lerp(e_dom, e2, y2, e3, y3);
        else                     pct = y3;
    } else {
        if (e_dom < e0 * 0.5) pct = y0;
        else if (e_dom < e2) pct = y1;
        else if (e_dom < e3) pct = y2;
        else                 pct = y3;
    }

    raw_pwm = (pct * 255.0) * 0.01;
    if (use_sb && st->aux_d[0] >= 20.0) {
        double sb_adj = dkiss_clamp_d((st->aux_d[0] - (a_xmb - 19.0)) * 0.25, -4.0, 6.0);
        if (sb_adj < 0.0 && (e_dom > -0.5 || v_dom > 1.2)) sb_adj = 0.0;
        raw_pwm += sb_adj;
    }
    if (use_boost && v_dom > 2.0 && e_dom > -2.0) {
        raw_pwm += dkiss_clamp_d((v_dom - 2.0) * 1.5, 0.0, 10.0);
    }
    raw_pwm = dkiss_clamp_d(raw_pwm, (double)st->fanmin, (double)st->fanmax);

    if (use_veto && ((ec > -3.0 && vc > DKISS_RISE_VETO_CPM) || (er > -3.0 && vr > DKISS_RISE_VETO_CPM) ||
                     vc > 1.50 || vr > 1.50)) veto_dn = 1;
    if (use_lin && use_ema) {
        if (e_dom > 0.35 && raw_pwm < (double)st->fanmax) {
            st->aux_d[2] = dkiss_clamp_d(st->aux_d[2] + 0.035 * (e_dom - 0.35) * dt_ctrl, 0.0, 10.0);
        } else if (e_dom < -0.25 && !veto_dn && st->aux_d[2] > 0.0) {
            st->aux_d[2] = dkiss_clamp_d(st->aux_d[2] - 0.03 * dt_ctrl, 0.0, 10.0);
        }
        raw_pwm = dkiss_clamp_d(raw_pwm + st->aux_d[2], (double)st->fanmin, (double)st->fanmax);
    }
    fast_u  = (tc > st->ac_eff + in->tol || tr > st->ar_eff + in->tol ||
               (e_dom > 0.0 && v_dom >= 2.5)) ? 1 : 0;
    eff_ret = (e_dom <= -2.50 && ret_dn > 2) ? (ret_dn / 2) : ret_dn;

    if (use_ema) {
        double a_pwm = (raw_pwm >= st->aux_d[1]) ? (fast_u ? 0.50 : 0.25) : 0.12;
        st->aux_d[1] = dkiss_clamp_d(st->aux_d[1] + a_pwm * (raw_pwm - st->aux_d[1]),
                                     (double)st->fanmin, (double)st->fanmax);
    } else {
        st->aux_d[1] = raw_pwm;
    }

    diff = st->aux_d[1] - (double)st->pwm_cur;
    if (st->aux_i[0] > 0) st->aux_i[0]--;
    st->dir = 0; st->mot = 'M';

    if (diff >= 1.25) {
        int max_up = fast_u ? 3 : 1;
        int p_tgt  = dkiss_clamp_i(dkiss_round_i(st->aux_d[1]), st->fanmin, st->fanmax);
        if (p_tgt <= st->pwm_cur) p_tgt = st->pwm_cur + 1;
        if (p_tgt > st->pwm_cur + max_up) p_tgt = st->pwm_cur + max_up;
        st->pwm_cur  = dkiss_clamp_i(p_tgt, st->fanmin, st->fanmax);
        st->aux_i[0] = eff_ret;
        st->dir      = 1;
        st->mot      = 'S';
    } else if (diff <= -1.75 && !veto_dn && st->aux_i[0] == 0) {
        st->pwm_cur  = dkiss_clamp_i(st->pwm_cur - 1, st->fanmin, st->fanmax);
        st->aux_i[0] = eff_ret;
        st->dir      = -1;
        st->mot      = 'D';
    }

    dkiss_xmb_eq_atualiza(st, tc, tr, a_xmb, vc, vr, em_jogo);

    ec = tc - st->ac_eff; er = tr - st->ar_eff;
    st->tel_a1_eff = st->ac_eff;
    st->tel_a2_eff = st->ar_eff;
    st->tel_e      = (ec >= er) ? ec : er;
    st->tel_vc_cpm = vc;
    st->tel_vr_cpm = vr;
    st->tel_c_dn   = st->ac_eff + e0;
    st->tel_c_up   = st->ac_eff + e2;
    st->tel_u_raw  = raw_pwm;
    st->tel_flags  = ((st->dir > 0) ? 1U : 0U) | ((st->dir < 0) ? 2U : 0U)
                   | (veto_dn ? 4U : 0U) | (fast_u ? 8U : 0U)
                   | (st->sb_boot_ok ? 16U : 0U) | (slew_on ? 32U : 0U);
    return st->pwm_cur;
}

#endif /* DFAN_ENGINE_PLI_H */
