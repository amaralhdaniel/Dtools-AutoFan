/*
 * @DFAN_ENGINE_API      1
 * @DFAN_ENGINE_NAME     TSM
 * @DFAN_ENGINE_DESC     TSM state machine (ECO/Cruise/Heat/Boost) + SB + Purge
 * @DFAN_ENGINE_STEP     dfan_tsm_passo
 * @DFAN_ENGINE_FLAGS    DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND
 * @DFAN_ENGINE_PRIO     190
 * @DFAN_ENGINE_REQUIRES dfan_p8_base.h
 * @DFAN_ENGINE_P8_META  dfan_tsm_p8_meta
 * @DFAN_ALVO_BIAS       -0.25
 */
#ifndef DFAN_ENGINE_TSM_H
#define DFAN_ENGINE_TSM_H

#include "dfan_p8_base.h"

#define DTSM_M_ECO   0x01U
#define DTSM_M_BOOST 0x02U
#define DTSM_M_PRE   0x04U
#define DTSM_M_SB    0x08U
#define DTSM_M_VETO  0x10U

static const dfan_p8_meta_t dfan_tsm_p8_meta = {
    DFAN_UI_TXT("TSM &mdash; Thermal State Machine"),
    -25,    /* Ajuste de Alvo padrao: -0.25 C (afinado na Passada 2) */
    0x1BU,  /* Modulos padrao: ECO | Boost | SB | Veto Desc */
    5U,
    3U,     /* separador '|' apos Preload */
    { DFAN_UI_TXT("ECO"), DFAN_UI_TXT("Boost"), DFAN_UI_TXT("Preload"), DFAN_UI_TXT("SB"), DFAN_UI_TXT("Drop Veto"), (const char *)0, (const char *)0 },
    DFAN_UI_TXT("Link ratio (Step Up -&gt; Boost | Hold Up -&gt; Hold Down)"),
    {
        { DFAN_UI_TXT("Upper Band"), DFAN_UI_TXT("&deg;C"), 125,  50, 350, 25, 100 },
        { DFAN_UI_TXT("ECO Margin"), DFAN_UI_TXT("&deg;C"),  75,  25, 300, 25, 100 },
        { DFAN_UI_TXT("Step Up"),    DFAN_UI_TXT("PWM"),      2,   1,  10,  1,   1 },
        { DFAN_UI_TXT("Step Down"),  DFAN_UI_TXT("PWM"),      1,   1,   6,  1,   1 },
        { DFAN_UI_TXT("Hold Up"),    DFAN_UI_TXT("s"),        4,   1,  20,  1,   1 },
        { DFAN_UI_TXT("Hold Down"),  DFAN_UI_TXT("s"),       10,   3,  45,  1,   1 },
        { DFAN_UI_TXT("Boost Vel"),  DFAN_UI_TXT("C/m"),    200, 100, 600, 25, 100 },
        { DFAN_UI_TXT("Boost Step"), DFAN_UI_TXT("PWM"),      5,   2,  15,  1,   1 }
    }
};

static int dfan_tsm_passo(dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                          const sdut_tabela_t *dut, const dfan_step_in_t *in,
                          int *fez_reset_o) {
    dfan_p8_cfg_t cfg;
    unsigned char mods;
    int    use_eco, use_boost, use_pre, use_sb, use_veto;
    double banda, eco_m, boost_v, bias;
    int    step_up, step_dn, hold_up, hold_dn, step_bst;
    double tc, tr, sb_c, a_xmb, ac_req, ar_req;
    int    pwm_hw, em_jogo, p_anc, prg_ret = 0;
    double vc = 0.0, vr = 0.0, ec, er, e_dom, v_dom, e_inst, e_up, banda_eff;
    int    state, veto_dn = 0, fast_u = 0, slew_on = 0, next_pwm, cena, hold_dn_eff;

    if (fez_reset_o) *fez_reset_o = 0;
    dfan_p8_cfg_load(&dfan_tsm_p8_meta, &cfg);
    mods      = cfg.mods;
    use_eco   = (mods & DTSM_M_ECO)   ? 1 : 0;
    use_boost = (mods & DTSM_M_BOOST) ? 1 : 0;
    use_pre   = (mods & DTSM_M_PRE)   ? 1 : 0;
    use_sb    = (mods & DTSM_M_SB)    ? 1 : 0;
    use_veto  = (mods & DTSM_M_VETO)  ? 1 : 0;

    banda    = (double)cfg.p[0] * 0.01;
    eco_m    = (double)cfg.p[1] * 0.01;
    step_up  = (int)cfg.p[2];
    step_dn  = (int)cfg.p[3];
    hold_up  = (int)cfg.p[4];
    hold_dn  = (int)cfg.p[5];
    boost_v  = (double)cfg.p[6] * 0.01;
    step_bst = (int)cfg.p[7];
    if (step_bst < step_up) step_bst = step_up;
    bias     = (double)cfg.bias_c100 * 0.01;

    tc      = in->tc;
    tr      = in->tr;
    sb_c    = in->sb_c;
    pwm_hw  = in->pwm_hw;
    a_xmb   = in->a_xmb;
    em_jogo = in->em_jogo;
    ac_req  = (em_jogo ? in->a_cell : a_xmb) + bias;
    ar_req  = (em_jogo ? in->a_rsx  : a_xmb) + bias;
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
        st->cnt_up   = 0;
        st->cnt_dn   = 0;
        st->h_idx    = 0;
        st->h_cnt    = 0;
        st->aux_i[1] = em_jogo;
        st->aux_i[2] = 0; /* rampa de Preload inativa */
        st->aux_d[0] = (sb_c >= 20.0) ? sb_c : 0.0;
        if (use_sb && sb_c >= 20.0 && !st->sb_boot_ok) {
            p_ini = dfan_p8_sb_boot(st, sb_c, a_xmb + bias, p_anc, p_ini);
        }
        st->pwm_cur = p_ini;
    } else {
        (void)dfan_p8_sync_hw_t(st, pwm_hw, tc, tr);
        st->tc_f += DKISS_EMA_ALPHA * (tc - st->tc_f);
        st->tr_f += DKISS_EMA_ALPHA * (tr - st->tr_f);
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
        /* Arma rampa suave de Preload (+3 PWM/tick ate p_anc) ao entrar em jogo sem salto brusco */
        if (use_pre && em_jogo && !st->aux_i[1] && st->pwm_cur < p_anc) {
            st->aux_i[2] = 1;
        } else if (!em_jogo || !use_pre || st->pwm_cur >= p_anc) {
            st->aux_i[2] = 0;
        }
        st->aux_i[1] = em_jogo;
        if (use_sb && sb_c >= 20.0) {
            if (st->aux_d[0] < 20.0) st->aux_d[0] = sb_c;
            else st->aux_d[0] += 0.05 * (sb_c - st->aux_d[0]);
        }
    }

    dfan_p8_ring_push(st, 12, 4, st->tc_f, st->tr_f, &vc, &vr);

    ec    = st->tc_f - st->ac_eff;
    er    = st->tr_f - st->ar_eff;
    e_dom = (ec >= er) ? ec : er;
    v_dom = (ec >= er) ? vc : vr;
    {
        double ec_i = tc - st->ac_eff;
        double er_i = tr - st->ar_eff;
        e_inst = (ec_i >= er_i) ? ec_i : er_i;
        if (v_dom >= 1.00) {
            e_up = (e_inst > e_dom) ? e_inst : e_dom;
        } else {
            double e_soft = e_inst - 0.25;
            e_up = (e_soft > e_dom) ? e_soft : e_dom;
        }
    }
    if (use_veto && ((ec > -3.0 && vc > 0.25) || (er > -3.0 && vr > 0.25) ||
                     vc > 1.25 || vr > 1.25)) veto_dn = 1;
    fast_u = (tc > st->ac_eff + in->tol || tr > st->ar_eff + in->tol) ? 1 : 0;

    banda_eff   = banda;
    hold_dn_eff = hold_dn;
    if (use_sb && st->aux_d[0] >= 20.0) {
        double sb_hot = dkiss_clamp_d((st->aux_d[0] - (a_xmb - 17.0)) / 8.0, 0.0, 1.0);
        banda_eff   = banda - 0.25 * sb_hot;
        if (banda_eff < 0.40) banda_eff = 0.40;
        hold_dn_eff = hold_dn + dkiss_round_i(sb_hot * 4.0);
    }

    if (use_boost && ((e_up > banda_eff && v_dom >= boost_v) || (e_up > banda_eff + 1.50 && v_dom > 0.0))) {
        state = 3;
        cena  = DKISS_CENA_BOOST;
    } else if ((e_up > banda_eff && v_dom > -0.60) || fast_u) {
        state = 2;
        cena  = DKISS_CENA_M2;
    } else if (use_eco && e_dom <= -eco_m && !veto_dn) {
        state = 0;
        cena  = DKISS_CENA_ECO;
    } else {
        state = 1;
        cena  = DKISS_CENA_AUTO;
    }

    next_pwm = st->pwm_cur;
    if (st->aux_i[2] && st->pwm_cur < p_anc && state <= 1) {
        int p_step = st->pwm_cur + 3;
        if (p_step >= p_anc) {
            p_step = p_anc;
            st->aux_i[2] = 0;
        }
        next_pwm = p_step;
        st->cnt_up = 0;
        st->cnt_dn = 0;
        cena = DKISS_CENA_P2_AQ;
    } else if (state == 3) {
        int req_bst = (fast_u && v_dom >= boost_v) ? 1 : ((hold_up < 3) ? hold_up : 3);
        st->aux_i[2] = 0;
        st->cnt_dn = 0;
        st->cnt_up++;
        if (st->cnt_up >= req_bst) {
            next_pwm += step_bst;
            st->cnt_up = 0;
        }
    } else if (state == 2) {
        st->aux_i[2] = 0;
        st->cnt_dn = 0;
        st->cnt_up++;
        if (st->cnt_up >= hold_up) {
            int inc = (v_dom >= 1.25 && e_up > banda_eff + 0.25) ? (step_up + 1) : step_up;
            next_pwm += inc;
            st->cnt_up = 0;
        }
    } else if (state == 0) {
        int req_dn = hold_dn_eff;
        if (e_dom <= -(eco_m + 1.50)) {
            req_dn = (hold_dn_eff + 1) / 2;
            if (req_dn < 2) req_dn = 2;
        }
        st->cnt_up = 0;
        st->cnt_dn++;
        if (st->cnt_dn >= req_dn) {
            next_pwm -= step_dn;
            st->cnt_dn = 0;
        }
    } else {
        st->cnt_up = 0;
        st->cnt_dn = 0;
    }

    next_pwm = dkiss_clamp_i(next_pwm, st->fanmin, st->fanmax);
    if (next_pwm > st->pwm_cur) {
        st->dir = 1;  st->mot = 'S';
    } else if (next_pwm < st->pwm_cur) {
        st->dir = -1; st->mot = 'D';
    } else {
        st->dir = 0;  st->mot = 'M';
    }
    st->pwm_cur = next_pwm;
    dkiss_xmb_eq_atualiza(st, tc, tr, a_xmb, vc, vr, em_jogo);

    ec = tc - st->ac_eff; er = tr - st->ar_eff;
    st->tel_a1_eff = st->ac_eff;
    st->tel_a2_eff = st->ar_eff;
    st->tel_e      = (ec >= er) ? ec : er;
    st->tel_vc_cpm = vc;
    st->tel_vr_cpm = vr;
    st->tel_c_dn   = st->ac_eff - eco_m;
    st->tel_c_up   = st->ac_eff + banda_eff;
    st->tel_u_raw  = -1.0;
    st->tel_flags  = ((st->dir > 0) ? 1U : 0U) | ((st->dir < 0) ? 2U : 0U)
                   | (veto_dn ? 4U : 0U) | (fast_u ? 8U : 0U)
                   | (st->sb_boot_ok ? 16U : 0U) | (slew_on ? 32U : 0U)
                   | ((unsigned int)(cena & DKISS_TF_CENA_MASK) << DKISS_TF_CENA_SHIFT);
    return st->pwm_cur;
}

#endif /* DFAN_ENGINE_TSM_H */
