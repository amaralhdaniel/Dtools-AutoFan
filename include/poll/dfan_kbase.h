/* ============================================================================
 * dfan_kbase.h - Base e Contrato API v1 dos engines dinamicos Dtools AutoFan
 * Sem nomes de engines fixos; struct unica em RAM, sem math.h, C89/gnu99.
 * ============================================================================ */
#ifndef DFAN_KBASE_H
#define DFAN_KBASE_H

#define DFAN_ENGINE_API_VER   1

#define DFAN_KISS_CTRL_ID    "DFAN_r18"
#define DFAN_KISS_CTRL_DESC  "Dtools AutoFan Modular r18 - KEEP IT SIMPLE"
#define DFAN_KISS_TK         3       /* passadas por 3 s (3 = laco de 1 Hz)          */

/* Flags de capacidade declaradas por cada engine em poll/engines/ (.h) */
#define DFAN_EF_NONE         0x00U
#define DFAN_EF_PURGE        0x01U   /* habilita checkbox Purge + timeouts na UI     */
#define DFAN_EF_BOOST        0x02U   /* habilita slider/campo Boost na UI            */
#define DFAN_EF_GD_TREND     0x04U   /* Guarda fornece tendencia propria na emerg.   */
#define DFAN_EF_V515         0x08U   /* engine analitico baseado em dfancontrol.h     */
#define DFAN_EF_SB           0x10U   /* engine utiliza leitura da Southbridge         */
#define DFAN_EF_P8           0x20U   /* engine unificado 8 parametros + modulos + bias */

#define DKISS_TREND_WIN      25      /* janela de tendencia para veto de descida (s) */
#define DKISS_BIAS_C         0.25    /* ancora suave dentro de [alvo, alvo+tol]      */
#define DKISS_WORK_SCALE     0.95    /* escala da curva na faixa de trabalho         */
#define DKISS_COLD_SC_COLD   5.50    /* rampa fria esticada em boot frio (SB baixa)  */
#define DKISS_COLD_SC_WARM   1.80    /* rampa fria curta em boot quente (SB alta)    */
#define DKISS_HYST_IN        2.50    /* histerese doce na faixa de trabalho (C)      */
#define DKISS_HYST_FAR       5.25    /* histerese larga longe da faixa (C)           */
#define DKISS_HYST_STEP_K    0.12    /* bonus de histerese por PWM extra             */
#define DKISS_EMA_ALPHA      0.20    /* filtro leve Q8.8 (tau ~4 s a 1 Hz)           */
#define DKISS_ALVO_SLEW      0.04    /* rampa suave quando alvo cai (C/s)            */
#define DKISS_RISE_VETO_CPM  0.35    /* veta descida se chip sobe > 0,35 C/min       */
#define DKISS_DWELL_UP       6       /* confirmacao normal para subir (s)            */
#define DKISS_DWELL_FAST     2       /* confirmacao acima de alvo+tol (s)            */
#define DKISS_DWELL_DN       26      /* confirmacao normal para descer (s)           */
#define DKISS_DWELL_DN_FAST  6       /* alivio rapido em folga larga (s)             */
#define DKISS_DN_FAST_MARG   2.25    /* folga abaixo de TempD para alivio rapido (C) */
#define DKISS_EMERG_C        81.50   /* corte duro 100% (255 PWM)                    */
#ifndef MIN_FANSPEED
#define MIN_FANSPEED            (20)
#endif
#ifndef MIN_FANSPEED_8BIT
#define MIN_FANSPEED_8BIT       (0x33)
#endif
#define DKISS_PMIN_DEF       MIN_FANSPEED_8BIT /* piso 8-bit em fancontrol.h (0x33 = 20%)  */
#define DKISS_PMAX_DEF       255     /* 100% (255/255)                               */
#define DKISS_PULSO_STEPS    3       /* +3 degraus no Manual Temporario (Purge)      */
#define DKISS_PULSO_DELTA_C  (-2.50) /* meta Piso_Janela = Alvo_XMB - 2,50 C         */
#define DKISS_PURGE_PWM_MIN    72      /* piso minimo do Purge em jogo (28.24%)      */
#define DKISS_PURGE_PWM_HOT    80      /* entrada quente folga <= 2.00 C (31.37%)     */
#define DKISS_PURGE_FOLGA_HOT  2.00    /* limiar de folga para PWM 80 (C)             */
#define DKISS_PURGE_FOLGA_MID  2.50    /* limiar intermediario de folga para PWM 78 (C)*/

/* Codigos opcionais de fase nos bits 8..11 de tel_flags (0 = modo padrao sem fases) */
#define DKISS_TF_CENA_SHIFT  8
#define DKISS_TF_CENA_MASK   0x0F
#define DKISS_CENA_AUTO      0
#define DKISS_CENA_P1_AQ     1
#define DKISS_CENA_P1_SEG    2
#define DKISS_CENA_P2_AQ     3
#define DKISS_CENA_P2_SEG    4
#define DKISS_CENA_DERIVA    5
#define DKISS_CENA_M1_GAP    6
#define DKISS_CENA_M1_CRUZ   7
#define DKISS_CENA_M2        8
#define DKISS_CENA_ECO       9
#define DKISS_CENA_CH_JOVEM  12
#define DKISS_CENA_CH_SOAK   13
#define DKISS_CENA_BOOST     14
#define DKISS_TF_BOOST       0x80    /* bit 7 de tel_flags: rotacao elevada por Boost (inibe ROT_ALTA) */

typedef struct {
    int    pwm;
    double c_up;
    double c_dn;
    double r_up;
    double r_dn;
} dkiss_step_t;

typedef struct {
    int              init;
    int              sb_boot_ok;
    int              fanmin;
    int              fanmax;

    const void      *dut_ptr;
    double           tbl_ac;
    double           tbl_ar;
    double           tbl_tol;
    int              tbl_mode;       /* tag de cache da tabela (unico por familia)   */
    int              n_steps;

    double           tc_f;
    double           tr_f;
    double           ac_eff;
    double           ar_eff;
    double           cold_scale;     /* calibrado 1x no boot pela SB (fixo na sessao)*/

    double           hc[DKISS_TREND_WIN + 1];
    double           hr[DKISS_TREND_WIN + 1];
    int              h_idx;
    int              h_cnt;

    int              idx_cur;
    int              pwm_cur;
    int              cnt_up;
    int              cnt_dn;
    int              dir;            /* -1 descendo, 0 estavel, +1 subindo           */
    char             mot;            /* 'M'=manter, 'S'=subir, 'D'=descer, 'P'=purge */

    int              xmb_calm_n;
    int              xmb_eq_pwm;
    double           xmb_eq_alvo;
    double           xmb_eq_temp;    /* temperatura real medida no equilibrio XMB */
    double           xmb_eq_dtsb;    /* dt_sb congelado no instante do equilibrio XMB */
    int              xmb_eq_ok;      /* 1 = equilibrio XMB validado (pos-600s, alvo real) */

    double           tel_a1_eff;
    double           tel_a2_eff;
    double           tel_e;
    double           tel_vc_cpm;
    double           tel_vr_cpm;
    double           tel_c_dn;
    double           tel_c_up;
    int              tel_flags;      /* b0=UP b1=DN b2=VETO b3=FAST b4=SB b5=SLW b6=PRG b8..11=CENA */
    double           tel_u_raw;      /* demanda bruta continua em PWM (< 0.0 = nao suportado) */

    /* Campos auxiliares de estado continuo (disponiveis para engines de estudo/PI/PID/fases) */
    double           aux_d[8];
    int              aux_i[12];
} dfan_kiss_st_t;

/* Estado generico do Manual Temporario (Purge) no Guarda */
typedef struct {
    int  ativo;
    int  boot_ok;
    int  ig_ant;
    int  pwm_retorno;
    int  pwm_manual;
    int  rem_ms;
} dfan_purge_st_t;

/* Pacote unificado de entradas passado a qualquer engine compativel com API v1 */
typedef struct {
    double       tc;
    double       tr;
    double       sb_c;
    int          pwm_hw;
    double       a_cell;
    double       a_rsx;
    double       a_xmb;
    double       tol;
    int          em_jogo;
    int          purge_en;
    int          to_jogo_s;
    int          to_xmb_s;
    unsigned int dt_ms;
    double       boost_max;
} dfan_step_in_t;

#ifndef DFAN_DUT_TABELA_ALIAS
#define DFAN_DUT_TABELA_ALIAS
typedef sdut_tabela_t dut_tabela_t;
#endif

typedef int (*dfan_step_fn_t)(dfan_kiss_st_t *st,
                              dfan_purge_st_t *pg,
                              const sdut_tabela_t *dut,
                              const dfan_step_in_t *in,
                              int *fez_reset_o);

/* Contrato da Familia Unificada de 8 Parametros (DFAN_EF_P8: PID, PLI, TSM, FLC) */
#define DFAN_P8_COUNT        8
#define DFAN_P8_MAX_MODS     7
#define DFAN_P8_MAX_ENG      8

typedef struct {
    const char *nome;
    const char *unid;
    short       def_val;
    short       min_val;
    short       max_val;
    short       step_val;
    short       scale;      /* 1 = inteiro, 100 = x0.01 */
} dfan_p8_param_t;

typedef struct {
    const char     *titulo;
    short           bias_def_c100;
    unsigned char   mods_def;
    unsigned char   mods_n;
    unsigned char   mods_sep;
    const char     *mod_nomes[DFAN_P8_MAX_MODS];
    const char     *trava_desc;
    dfan_p8_param_t params[DFAN_P8_COUNT];
} dfan_p8_meta_t;

typedef struct {
    short         p[DFAN_P8_COUNT];
    short         bias_c100;
    unsigned char mods;
    unsigned char lock;
    unsigned char init;
} dfan_p8_cfg_t;

/* Ponteiro ativo sincronizado em dfan_engine_exec() antes do step_fn() */
static const dfan_p8_cfg_t *dfan_p8_active_cfg = (const dfan_p8_cfg_t *)0;

typedef struct {
    const char            *nome;
    const char            *desc;
    unsigned int           flags;
    int                    prio;
    dfan_step_fn_t         step_fn;
    int                    bias_def_c100;
    int                    p8_slot;
    const dfan_p8_meta_t  *p8_meta;
} dfan_engine_desc_t;

/* Helpers utilitarios (static inline/unused-safe para C89 e gnu99) */
static int dkiss_clamp_i(int v, int lo, int hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static double dkiss_clamp_d(double v, double lo, double hi) {
    return (v < lo) ? lo : ((v > hi) ? hi : v);
}

static int dkiss_round_i(double x) {
    return (x >= 0.0) ? (int)(x + 0.5) : (int)(x - 0.5);
}

static double dkiss_pow065(double u) {
    double g;
    int i;
    if (u <= 0.0) return 0.0;
    if (u >= 1.0) return 1.0;
    g = 0.5 * (1.0 + u);
    for (i = 0; i < 5; i++) g = 0.5 * (g + u / g);
    return g * (0.70 + 0.30 * u);
}

static void dfan_purge_init(dfan_purge_st_t *pg) {
    pg->ativo       = 0;
    pg->boot_ok     = 0;
    pg->ig_ant      = -1;
    pg->pwm_retorno = DKISS_PMIN_DEF;
    pg->pwm_manual  = DKISS_PMIN_DEF;
    pg->rem_ms      = 0;
}

static void dfan_purge_cancela(dfan_purge_st_t *pg) {
    pg->ativo  = 0;
    pg->rem_ms = 0;
}

static void dfan_purge_sync_cena(dfan_purge_st_t *pg, int em_jogo) {
    pg->ativo   = 0;
    pg->rem_ms  = 0;
    pg->boot_ok = 1;
    pg->ig_ant  = em_jogo;
}

static void dfan_kiss_init(dfan_kiss_st_t *st) {
    int i;
    unsigned char *p = (unsigned char *)st;
    for (i = 0; i < (int)sizeof(*st); i++) p[i] = 0;
    st->fanmin     = DKISS_PMIN_DEF;
    st->fanmax     = DKISS_PMAX_DEF;
    st->pwm_cur    = DKISS_PMIN_DEF;
    st->cold_scale = 0.5 * (DKISS_COLD_SC_COLD + DKISS_COLD_SC_WARM);
    st->tbl_mode   = -1;
    st->mot        = 'M';
    st->tel_u_raw  = -1.0;
}

static void dfan_kiss_limites(dfan_kiss_st_t *st, int min_pct, int max_pct) {
    int pmin = dkiss_clamp_i((min_pct * 255 + 99) / 100, MIN_FANSPEED_8BIT, 200);
    int pmax = dkiss_clamp_i((max_pct * 255 + 99) / 100, pmin, 255);
    st->fanmin = pmin;
    st->fanmax = pmax;
}

/* Reset fresco do Guarda: zera estado dinamico preservando calibracao SB e xmb_eq_pwm */
static void dfan_kiss_reset_fresco(dfan_kiss_st_t *st, int pwm_atual) {
    int i;
    int p = dkiss_clamp_i(pwm_atual, st->fanmin, st->fanmax);
    st->init     = 0;
    st->tbl_mode = -1;
    st->pwm_cur  = p;
    st->cnt_up   = 0;
    st->cnt_dn   = 0;
    st->h_idx    = 0;
    st->h_cnt    = 0;
    st->dir      = 0;
    st->mot      = 'M';
    st->tel_u_raw = -1.0;
    for (i = 0; i <= DKISS_TREND_WIN; i++) { st->hc[i] = 0.0; st->hr[i] = 0.0; }
    for (i = 0; i < 8;  i++) st->aux_d[i] = 0.0;
    for (i = 0; i < 12; i++) st->aux_i[i] = 0;
}

/* Registra equilibrio real na XMB (somente encostado no alvo, taxa calma e PWM >= 50) */
static void dkiss_xmb_eq_atualiza(dfan_kiss_st_t *st, double tc, double tr,
                                  double a_xmb, double vc, double vr, int em_jogo) {
    double tmax = (tc >= tr) ? tc : tr;
    double vc_a = (vc < 0.0) ? -vc : vc;
    double vr_a = (vr < 0.0) ? -vr : vr;
    if (!em_jogo && st->dir == 0 && st->pwm_cur >= 50
        && tmax >= a_xmb - 1.0 && tmax <= a_xmb + 0.5
        && vc_a <= 0.50 && vr_a <= 0.50) {
        if (st->xmb_calm_n < 1000) st->xmb_calm_n++;
        if (st->xmb_calm_n >= 45) {
            st->xmb_eq_pwm  = st->pwm_cur;
            st->xmb_eq_alvo = a_xmb;
            st->xmb_eq_temp = tmax;
        }
    } else if (em_jogo || st->dir != 0 || tmax < a_xmb - 1.0 || tmax > a_xmb + 0.5) {
        st->xmb_calm_n = 0;
    }
}

static int dfan_kiss_step_plus(const dfan_kiss_st_t *st, int pwm_base, int delta) {
    return dkiss_clamp_i(pwm_base + delta, st->fanmin, st->fanmax);
}

static void dfan_kiss_obs(dfan_kiss_st_t *st, double tc, double tr, double a1_req, double a2_req, int pwm_out) {
    double vc = 0.0, vr = 0.0, ec, er;
    if (!st->init) {
        st->tc_f = tc;
        st->tr_f = tr;
    } else {
        st->tc_f += DKISS_EMA_ALPHA * (tc - st->tc_f);
        st->tr_f += DKISS_EMA_ALPHA * (tr - st->tr_f);
    }
    if (st->mot != 'P' || st->h_idx < 0 || st->h_idx >= (DKISS_TREND_WIN + 1) || st->h_cnt < 0 || st->h_cnt > (DKISS_TREND_WIN + 1)) {
        st->h_idx = 0;
        st->h_cnt = 0;
    }
    st->hc[st->h_idx] = st->tc_f;
    st->hr[st->h_idx] = st->tr_f;
    st->h_idx = (st->h_idx + 1) % (DKISS_TREND_WIN + 1);
    if (st->h_cnt < DKISS_TREND_WIN + 1) st->h_cnt++;
    if (st->h_cnt >= 3) {
        int old_i = (st->h_idx - st->h_cnt + (DKISS_TREND_WIN + 1)) % (DKISS_TREND_WIN + 1);
        double dt = (double)(st->h_cnt - 1);
        if (st->hc[old_i] >= 10.0 && st->hr[old_i] >= 10.0) {
            vc = (st->tc_f - st->hc[old_i]) * (60.0 / dt);
            vr = (st->tr_f - st->hr[old_i]) * (60.0 / dt);
        }
    }
    ec = tc - a1_req;
    er = tr - a2_req;
    st->tel_a1_eff = a1_req;
    st->tel_a2_eff = a2_req;
    st->tel_e      = (ec >= er) ? ec : er;
    st->tel_vc_cpm = vc;
    st->tel_vr_cpm = vr;
    st->pwm_cur    = dkiss_clamp_i(pwm_out, st->fanmin, st->fanmax);
    st->idx_cur    = 0;
    st->dir        = 0;
    st->mot        = 'P';
    st->tel_flags  = (st->sb_boot_ok ? 16 : 0) | 64;
    st->tel_u_raw  = -1.0;
}

/* Evita warnings de funcoes auxiliares nao utilizadas quando nenhum engine ou subconjunto esta ativo */
static void dfan_kbase_ref_unused(void) {
    (void)dkiss_clamp_d; (void)dkiss_round_i; (void)dkiss_pow065;
    (void)dfan_purge_cancela; (void)dfan_purge_sync_cena; (void)dfan_kiss_step_plus;
    (void)dfan_kiss_obs; (void)dkiss_xmb_eq_atualiza; (void)dfan_p8_active_cfg; (void)dfan_kbase_ref_unused;
}

#endif /* DFAN_KBASE_H */
