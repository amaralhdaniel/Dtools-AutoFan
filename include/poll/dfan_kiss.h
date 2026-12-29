/* ============================================================================
 * dfan_kiss.h - Registro e Despachante Dinamico de Engines (ZERO nomes fixos)
 * Carrega automaticamente todos os engines de controle (dfan_engines_gen.h)
 * e engines de emergencia (dfan_emerg_gen.h) validados por scan_engines.py.
 * ============================================================================ */
#ifndef DFAN_KISS_H
#define DFAN_KISS_H

#include "dfan_build.h"
#include "dfan_kbase.h"
#include "dfan_ebase.h"
#include "dfan_engines_gen.h"
#include "dfan_emerg_gen.h"

static int dfan_str_eq(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == 0 && *b == 0) ? 1 : 0;
}

static int dfan_str_cmp_ci(const char *a, const char *b) {
    if (!a) return b ? -1 : 0;
    if (!b) return 1;
    while (*a && *b) {
        unsigned char ca = (unsigned char)*a;
        unsigned char cb = (unsigned char)*b;
        if (ca >= 'a' && ca <= 'z') ca = (unsigned char)(ca - ('a' - 'A'));
        if (cb >= 'a' && cb <= 'z') cb = (unsigned char)(cb - ('a' - 'A'));
        if (ca != cb) return (int)ca - (int)cb;
        a++; b++;
    }
    return (int)(unsigned char)*a - (int)(unsigned char)*b;
}

static int dfan_engine_count(void) { return DFAN_ENG_COUNT; }
static int dfan_engine_default_idx(void) { return (DFAN_ENG_COUNT > 0) ? DFAN_ENG_DEFAULT_IDX : 0; }
static int dfan_engine_sanitiza(int idx) {
    if (DFAN_ENG_COUNT <= 0) return 0;
    if (idx >= 0 && idx < DFAN_ENG_COUNT) return idx;
    return DFAN_ENG_DEFAULT_IDX;
}
static int dfan_engine_find_by_name(const char *nome) {
#if DFAN_ENG_COUNT > 0
    int i;
    if (!nome || !nome[0]) return -1;
    for (i = 0; i < DFAN_ENG_COUNT; i++) {
        if (dfan_str_eq(dfan_engines_tbl[i].nome, nome)) return i;
    }
#else
    (void)nome;
#endif
    return -1;
}
static int dfan_engine_find_or_default(const char *nome) {
    int idx = dfan_engine_find_by_name(nome);
    return (idx >= 0) ? idx : dfan_engine_default_idx();
}
static const char *dfan_engine_nome(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].nome;
#else
    (void)idx; return "NONE";
#endif
}
static const char *dfan_engine_desc(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].desc;
#else
    (void)idx; return "Nenhum engine em poll/engines/";
#endif
}
static unsigned int dfan_engine_flags(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].flags;
#else
    (void)idx; return DFAN_EF_NONE;
#endif
}
static int dfan_engine_tem_purge(int idx)    { return (dfan_engine_flags(idx) & DFAN_EF_PURGE) ? 1 : 0; }
static int dfan_engine_tem_boost(int idx)    { return (dfan_engine_flags(idx) & DFAN_EF_BOOST) ? 1 : 0; }
static int dfan_engine_is_v515(int idx)      { return (dfan_engine_flags(idx) & DFAN_EF_V515) ? 1 : 0; }
static int dfan_engine_usa_gd_trend(int idx) { return (dfan_engine_flags(idx) & DFAN_EF_GD_TREND) ? 1 : 0; }
static int dfan_engine_is_p8(int idx)        { return (dfan_engine_flags(idx) & DFAN_EF_P8) ? 1 : 0; }
static int dfan_engine_bias_def_c100(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].bias_def_c100;
#else
    (void)idx; return 0;
#endif
}
static int dfan_engine_p8_slot(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].p8_slot;
#else
    (void)idx; return -1;
#endif
}
static const dfan_p8_meta_t *dfan_engine_p8_meta(int idx) {
#if DFAN_ENG_COUNT > 0
    return dfan_engines_tbl[dfan_engine_sanitiza(idx)].p8_meta;
#else
    (void)idx; return (const dfan_p8_meta_t *)0;
#endif
}

/* Armazenamento independente em RAM por engine P8 (max DFAN_P8_MAX_ENG = 8) */
static dfan_p8_cfg_t dfan_p8_cfgs[DFAN_P8_MAX_ENG];

static void dfan_p8_cfg_reset_one(int idx) {
    int slot = dfan_engine_p8_slot(idx);
    const dfan_p8_meta_t *m = dfan_engine_p8_meta(idx);
    int i;
    if (slot < 0 || slot >= DFAN_P8_MAX_ENG || !m) return;
    for (i = 0; i < DFAN_P8_COUNT; i++) {
        dfan_p8_cfgs[slot].p[i] = m->params[i].def_val;
    }
    dfan_p8_cfgs[slot].bias_c100 = m->bias_def_c100;
    dfan_p8_cfgs[slot].mods      = m->mods_def;
    dfan_p8_cfgs[slot].lock      = 0U;
    dfan_p8_cfgs[slot].init      = 1U;
}

static dfan_p8_cfg_t *dfan_p8_cfg_get(int idx) {
    int slot = dfan_engine_p8_slot(idx);
    if (slot < 0 || slot >= DFAN_P8_MAX_ENG) return (dfan_p8_cfg_t *)0;
    if (!dfan_p8_cfgs[slot].init) dfan_p8_cfg_reset_one(idx);
    return &dfan_p8_cfgs[slot];
}

static void dfan_p8_cfg_sanitiza(int idx, dfan_p8_cfg_t *c) {
    const dfan_p8_meta_t *m = dfan_engine_p8_meta(idx);
    int i;
    unsigned char mask;
    if (!m || !c) return;
    for (i = 0; i < DFAN_P8_COUNT; i++) {
        int v = dkiss_clamp_i((int)c->p[i], (int)m->params[i].min_val, (int)m->params[i].max_val);
        c->p[i] = (short)v;
    }
    c->bias_c100 = (short)dkiss_clamp_i((int)c->bias_c100, -400, 400);
    mask = (m->mods_n >= 8U) ? 0xFFU : (unsigned char)((1U << m->mods_n) - 1U);
    c->mods = (unsigned char)(c->mods & mask);
    c->lock = c->lock ? 1U : 0U;
    c->init = 1U;
}

static int dfan_engine_exec(int idx, dfan_kiss_st_t *st, dfan_purge_st_t *pg,
                           const sdut_tabela_t *dut, const dfan_step_in_t *in, int *fez_reset_o) {
    if (fez_reset_o) *fez_reset_o = 0;
#if DFAN_ENG_COUNT > 0
    idx = dfan_engine_sanitiza(idx);
    dfan_p8_active_cfg = dfan_engine_is_p8(idx) ? (const dfan_p8_cfg_t *)dfan_p8_cfg_get(idx) : (const dfan_p8_cfg_t *)0;
    if (dfan_engines_tbl[idx].step_fn) return dfan_engines_tbl[idx].step_fn(st, pg, dut, in, fez_reset_o);
#else
    (void)idx; (void)st; (void)pg; (void)dut;
#endif
    return in ? in->pwm_hw : DKISS_PMIN_DEF;
}

/* --- Despachante de Engines de Emergencia (E00, E10, ... + fallback base 0-emerg) --- */
static int dfan_emerg_count(void) { return DFAN_EMERG_COUNT; }
static int dfan_emerg_default_idx(void) { return (DFAN_EMERG_COUNT > 0) ? DFAN_EMERG_DEFAULT_IDX : 0; }
static int dfan_emerg_sanitiza(int idx) {
    if (DFAN_EMERG_COUNT <= 0) return 0;
    if (idx >= 0 && idx < DFAN_EMERG_COUNT) return idx;
    return DFAN_EMERG_DEFAULT_IDX;
}
static int dfan_emerg_find_by_name(const char *nome) {
#if DFAN_EMERG_COUNT > 0
    int i;
    if (!nome || !nome[0]) return -1;
    for (i = 0; i < DFAN_EMERG_COUNT; i++) {
        if (dfan_str_cmp_ci(dfan_emergs_tbl[i].nome, nome) == 0) return i;
    }
#else
    (void)nome;
#endif
    return -1;
}
static int dfan_emerg_find_or_default(const char *nome) {
    int idx = dfan_emerg_find_by_name(nome);
    return (idx >= 0) ? idx : dfan_emerg_default_idx();
}
static const char *dfan_emerg_nome(int idx) {
#if DFAN_EMERG_COUNT > 0
    return dfan_emergs_tbl[dfan_emerg_sanitiza(idx)].nome;
#else
    (void)idx; return "PID";
#endif
}
static const char *dfan_emerg_desc(int idx) {
#if DFAN_EMERG_COUNT > 0
    return dfan_emergs_tbl[dfan_emerg_sanitiza(idx)].desc;
#else
    (void)idx; return "Resgate termico direto -> PID (preset corrente) + corte 83C + sensor";
#endif
}
static unsigned int dfan_emerg_flags(int idx) {
#if DFAN_EMERG_COUNT > 0
    return dfan_emergs_tbl[dfan_emerg_sanitiza(idx)].flags;
#else
    (void)idx; return DFAN_EMG_F_NONE;
#endif
}

/* Emergencia termica unica (sem e00.h/e10.h): 100% temperatura + sensor + transferencia direta ao PID */
static void dfan_emerg_fallback_base(dfan_emg_st_t *st, const dfan_emg_cfg_t *cfg,
                                     const dfan_emg_in_t *in, dfan_emg_out_t *out) {
    double t_av, t_pre, t_dsl, t_rec, tmax;
    int teto, real_80, eff_atuar;
    unsigned int flags_ant;

    dfan_emg_out_zero(out);
    if (!st || !cfg || !in) return;

    if (in->modo_c == 'P') {
        st->cnt_f12     = 0;
        st->dcnt_desl   = 0;
        st->prev_ok     = 0;
        st->glitch_prev = 0;
        return;
    }

    t_av  = cfg->t_aviso;
    t_pre = cfg->t_precorte;
    t_dsl = cfg->t_desl;
    t_rec = t_av - 6.0;
    teto  = (in->teto_pwm > (int)MIN_FANSPEED_8BIT && in->teto_pwm <= 166) ? in->teto_pwm : 166;

    /* 0. Filtro anti-glitch sem deadlock: rejeita no maximo 1 tick isolado (dt<=2.5s) sem sobrescrever PWM */
    if (in->sem_sens == 0 && st->prev_ok && !st->glitch_prev && in->dt_ms <= 2500U) {
        if (demg_abs_d(in->t1 - st->prev_t1) > 10.0 || demg_abs_d(in->t2 - st->prev_t2) > 10.0) {
            st->glitch_prev = 1;
            st->glitches_rej++;
            out->glitch_rej = 1;
            out->estagio    = st->estagio;
            out->flags      = st->flags;
            out->fator      = st->fator;
            out->v_obs      = st->ult_v;
            out->motivo     = "GLITCH_REJ";
            return;
        }
    }
    st->glitch_prev = 0;
    if (in->sem_sens == 0) {
        st->prev_t1 = in->t1;
        st->prev_t2 = in->t2;
        st->prev_ok = 1;
    }

    flags_ant = st->flags;

    /* 1. Protecao fisica de sensores (1 sensor continua pelo saudavel; 2 sensores trava fan segura >= 45%) */
    if (in->sem_sens > 0) {
        st->prev_ok     = 0;
        st->glitch_prev = 0;
    }
    if (in->sem_sens >= 2) {
        int p_safe = (in->pwm_cur >= 115) ? in->pwm_cur : 115;
        p_safe = demg_clamp_i(p_safe, in->fmin_p, teto);
        st->flags     = DFAN_EMGF_SENSOR;
        st->cnt_rec   = 0;
        st->dcnt_desl = 0;
        if (!(flags_ant & DFAN_EMGF_SENSOR) && !st->caixa_ligada) {
            out->liga_caixa  = 1;
            st->caixa_ligada = 1;
        }
        if (st->estagio < 2 || st->aviso_cd == 0) {
            out->show_popup = 1;
            st->aviso_cd    = 45;
        } else {
            st->aviso_cd--;
        }
        st->estagio       = 2;
        st->fator         = 1.50;
        out->estagio      = 2;
        out->flags        = st->flags;
        out->fator        = 1.50;
        out->pwm_desejado = p_safe;
        if (cfg->atuar_en || !cfg->teste_en || st->sim_alivio_ativo) out->pwm_out = p_safe;
        out->motivo       = "FALHA 2 SENSORES";
        return;
    }

    if (in->sem_sens == 1) {
        st->flags |= DFAN_EMGF_SENSOR;
        if (!(flags_ant & DFAN_EMGF_SENSOR)) {
            if (!st->caixa_ligada) { out->liga_caixa = 1; st->caixa_ligada = 1; }
            out->show_popup = 1;
            st->aviso_cd    = 45;
        }
        if (st->estagio < 2) st->estagio = 2;
    } else {
        if ((st->flags & DFAN_EMGF_SENSOR) && !(st->flags & DFAN_EMGF_TEMP_CRIT)) {
            st->estagio      = 0;
            st->cnt_rec      = 0;
            st->caixa_ligada = 0;
            out->encerrou    = 1;
        }
        st->flags &= ~DFAN_EMGF_SENSOR;
    }

    /* 2. Gatilho 100% por temperatura: transfere direto para o motor PID mantendo preset corrente */
    tmax      = (in->t1 >= in->t2) ? in->t1 : in->t2;
    real_80   = (tmax >= 80.0) ? 1 : 0;
    eff_atuar = (cfg->atuar_en || !cfg->teste_en || real_80 || st->sim_alivio_ativo) ? 1 : 0;

    if (tmax >= t_av || st->sim_alivio_ativo) {
        int lim_ticks = (tmax >= t_pre || st->sim_alivio_ativo) ? 1 : 3;
        st->cnt_rec = 0;
        if (st->cnt_f12 < 10) st->cnt_f12++;
        if (st->estagio >= 2 || st->cnt_f12 >= lim_ticks) {
            int borda = (st->estagio < 2 || !(flags_ant & DFAN_EMGF_TEMP_CRIT)) ? 1 : 0;
            st->estagio = 2;
            st->flags  |= DFAN_EMGF_TEMP_CRIT;
            if (!st->caixa_ligada) {
                out->liga_caixa  = 1;
                st->caixa_ligada = 1;
            }
            if (borda || st->aviso_cd == 0) {
                out->show_popup = 1;
                st->aviso_cd    = 45;
            } else {
                st->aviso_cd--;
            }
            out->precorte = (tmax >= t_pre) ? 1 : 0;
            out->motivo   = (tmax >= t_pre) ? "PRE_CORTE->PID" : "TEMP_80C->PID";
            if (eff_atuar) {
                if (in->has_engines) {
                    out->force_auto = 1;
                } else {
                    int p_r = demg_rampa_step(in->pwm_cur, teto, 0.0, tmax, t_dsl);
                    out->pwm_desejado = p_r;
                    out->pwm_out      = p_r;
                }
            }
        }
    } else {
        st->cnt_f12 = 0;
        if (st->estagio > 0 && in->sem_sens == 0) {
            if (st->aviso_cd > 0) st->aviso_cd--;
            if (tmax <= t_rec) {
                if (++st->cnt_rec >= 15) {
                    st->estagio          = 0;
                    st->flags            = 0U;
                    st->cnt_rec          = 0;
                    st->caixa_ligada     = 0;
                    st->sim_alivio_ativo = 0;
                    out->encerrou        = 1;
                }
            } else {
                st->cnt_rec = 0;
            }
            if (st->estagio >= 2 && (st->flags & DFAN_EMGF_TEMP_CRIT)) {
                out->motivo = "RESGATE_PID";
                if (eff_atuar && in->has_engines) out->force_auto = 1;
            }
        } else if (in->sem_sens == 0) {
            st->estagio = 0;
            st->flags   = 0U;
            st->cnt_rec = 0;
        }
    }

    /* 3. Circuito independente de corte termico (5 ticks seguidos >= t_desl -> 2a leitura) */
    if (tmax >= t_dsl) {
        if (++st->dcnt_desl >= 5) {
            st->dcnt_desl = 0;
            out->req_desl = 1;
        }
    } else {
        st->dcnt_desl = 0;
    }
    st->tprev_desl = tmax;

    st->fator       = (t_av > 10.0) ? (tmax / t_av) : 1.0;
    st->ult_v       = (in->t1 >= in->t2) ? in->vc_ext : in->vr_ext;
    out->estagio    = st->estagio;
    out->flags      = st->flags;
    out->fator      = st->fator;
    out->v_obs      = st->ult_v;
    out->sim_alivio = st->sim_alivio_ativo;
    if (in->sem_sens == 1 && !(st->flags & DFAN_EMGF_TEMP_CRIT)) out->motivo = "FALHA 1 SENSOR";
}

static void dfan_emerg_exec(int idx, dfan_emg_st_t *st, const dfan_emg_cfg_t *cfg,
                            const dfan_emg_in_t *in, dfan_emg_out_t *out) {
#if DFAN_EMERG_COUNT > 0
    idx = dfan_emerg_sanitiza(idx);
    if (dfan_emergs_tbl[idx].step_fn) {
        dfan_emergs_tbl[idx].step_fn(st, cfg, in, out);
        return;
    }
#else
    (void)idx;
#endif
    dfan_emerg_fallback_base(st, cfg, in, out);
}

static void dfan_kiss_ref_unused(void) {
    (void)dfan_str_eq; (void)dfan_str_cmp_ci; (void)dfan_engine_sanitiza; (void)dfan_engine_find_or_default;
    (void)dfan_engine_desc; (void)dfan_engine_tem_purge; (void)dfan_engine_tem_boost; (void)dfan_engine_is_v515;
    (void)dfan_engine_usa_gd_trend; (void)dfan_engine_is_p8; (void)dfan_engine_bias_def_c100;
    (void)dfan_engine_p8_slot; (void)dfan_engine_p8_meta; (void)dfan_p8_cfg_reset_one;
    (void)dfan_p8_cfg_get; (void)dfan_p8_cfg_sanitiza; (void)dfan_engine_exec;
    (void)dfan_emerg_count; (void)dfan_emerg_default_idx; (void)dfan_emerg_sanitiza;
    (void)dfan_emerg_find_by_name; (void)dfan_emerg_find_or_default; (void)dfan_emerg_nome;
    (void)dfan_emerg_desc; (void)dfan_emerg_flags; (void)dfan_emerg_fallback_base; (void)dfan_emerg_exec;
    (void)dfan_ebase_ref_unused;
    (void)dfan_kiss_ref_unused;
}

#endif /* DFAN_KISS_H */
