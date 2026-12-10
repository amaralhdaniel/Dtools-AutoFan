/* ============================================================================
 * dfan_ebase.h - Contrato API v1 dos Engines de Emergencia Dtools AutoFan
 * Sem dependencias de libc/stdio/math.h; RAM estatica (0 malloc); C89/gnu99.
 * ============================================================================ */
#ifndef DFAN_EBASE_H
#define DFAN_EBASE_H

#define DFAN_EMERG_API_VER    1

#ifndef MIN_FANSPEED_8BIT
#define MIN_FANSPEED_8BIT     (0x33)
#endif

/* Flags declaradas em @DFAN_EMERG_FLAGS */
#define DFAN_EMG_F_NONE       0x00U
#define DFAN_EMG_F_GLITCH     0x01U  /* possui filtro anti-glitch de 1 tick (>10 C/s) */
#define DFAN_EMG_F_PI_BASE    0x02U  /* assume direto com PI proprio sem trocar Manual->Auto */
#define DFAN_EMG_F_LEGACY     0x04U  /* legado: forca Manual/SYSCON -> AutoFan em emerg_temp */

/* Bitmask de flags de emergencia (compativel com AFL_EMG_* em fanlite.h) */
#define DFAN_EMGF_ROT_ALTA    0x01U  /* rotacao alta ou empurrao sem resposta */
#define DFAN_EMGF_SEM_RESP    0x02U  /* acima da faixa sem queda / fuga TTI */
#define DFAN_EMGF_TEMP_CRIT   0x04U  /* temperatura >= emerg_temp */
#define DFAN_EMGF_SENSOR      0x08U  /* falha de leitura de 1 ou 2 sensores */

/* Parametros dinamicos vindos do AUTOFAN_PRESETS.txt (# @DEF emerg_*) */
typedef struct {
    double t_aviso;      /* temperatura de entrada de emergencia (padrao 80.00 C) */
    double t_precorte;   /* ponto medio automatico: (t_aviso + t_desl) * 0.5      */
    double t_desl;       /* temperatura de desligamento (padrao 83.00 C)          */
    int    teste_en;     /* 0 = producao, 1 = modo teste (bancada)                */
    int    atuar_en;     /* 1 = atua no PWM do fan, 0 = sombra (respeita teto 80C)*/
    int    desl_en;      /* 1 = desligamento real, 0 = simulado (respeita 80C)    */
} dfan_emg_cfg_t;

/* Entradas por passada (~1 Hz) para o engine de emergencia */
typedef struct {
    double       t1;           /* temperatura CELL (C) */
    double       t2;           /* temperatura RSX (C)  */
    double       a1_eff;       /* alvo efetivo CELL (C)*/
    double       a2_eff;       /* alvo efetivo RSX (C) */
    double       tol;          /* tolerancia (C)       */
    int          pwm_req;      /* PWM pedido pelo engine/modo atual */
    int          pwm_cur;      /* PWM atual aplicado no hardware    */
    int          fmin_p;       /* piso PWM minimo (ex.: 41)         */
    int          fmax_p;       /* teto PWM de configuracao          */
    int          teto_pwm;     /* teto eletrico seguro (166 = 65.1%)*/
    int          xmb_eq;       /* equilibrio XMB registrado (ou 0)  */
    double       axmb_m;       /* alvo XMB no equilibrio            */
    int          p_anc;        /* ancora DUT da placa (ex.: 72)     */
    int          p_dut_j;      /* ancora DUT em jogo (ex.: 77)      */
    double       r60_c;        /* taxa 60s CELL (C/min)             */
    double       r60_r;        /* taxa 60s RSX (C/min)              */
    double       vc_ext;       /* tendencia CELL externa (C/min)    */
    double       vr_ext;       /* tendencia RSX externa (C/min)     */
    int          em_jogo;      /* 1 = jogo, 0 = XMB                 */
    int          modo_c;       /* 'A'=AutoFan, 'M'=Manual, 'S'=SYSCON, 'P'=PS2 */
    int          sem_sens;     /* 0 = ok, 1 = 1 sensor falhou, 2 = 2 sensores  */
    int          por_boost;    /* 1 = rotacao elevada apenas por boost frio     */
    int          alv_car_s;    /* segundos restantes de carencia reducao alvo   */
    int          has_engines;  /* 1 = ha engines de controle em poll/engines/   */
    unsigned int dt_ms;        /* delta de tempo desde ultima passada (ms)      */
} dfan_emg_in_t;

/* Saidas do engine de emergencia */
typedef struct {
    int          pwm_out;      /* >= 0 sobrescreve PWM fisico; -1 = sem override */
    int          pwm_desejado; /* PWM que a emergencia pede (mesmo se atuar=0)   */
    int          estagio;      /* 0=E0, 1=E1 (caixa-preta), 2=E2 (alerta/teto)   */
    unsigned int flags;        /* bitmask DFAN_EMGF_*                            */
    double       fator;        /* fator de severidade                            */
    double       v_obs;        /* velocidade observada dominante (C/min)         */
    int          force_auto;   /* 1 = E00 solicita Manual/SYSCON -> AutoFan      */
    int          precorte;     /* 1 = pre-corte ativo (CENA: EMERGENCIA / mot M) */
    int          glitch_rej;   /* 1 = glitch 1 tick rejeitado (ignorar leitura)  */
    int          liga_caixa;   /* 1 = borda de subida para ligar caixa-preta     */
    int          encerrou;     /* 1 = borda de encerramento apos 30s estavel     */
    int          show_popup;   /* 1 = exibir balao de alerta agora               */
    int          req_desl;     /* 1 = 6 passadas em >= t_desl -> conferir 2a leit*/
    int          sim_alivio;   /* 1 = alivio forcado pos-desligamento simulado   */
    const char  *motivo;       /* texto curto do motivo                          */
} dfan_emg_out_t;

/* Estado persistente em RAM estatica (compartilhado por E00, E10 e futuros Exx) */
typedef struct {
    int    init;
    int    estagio;
    unsigned int flags;
    int    cnt_f12;
    int    val_ok;
    int    cnt_rec;
    int    aviso_cd;
    int    pos_cd;
    double t_ent;
    int    pwm_ent;
    double fator;
    double pct_lim;
    int    ult_pwm;
    double ult_v;
    double ult_e;
    int    s2_ativo;
    int    s2_pwm;
    int    s2_cd;
    int    hist_estavel;
    int    sim_alivio_ativo;
    int    dcnt_desl;
    double tprev_desl;
    double prev_t1;
    double prev_t2;
    int    prev_ok;
    int    glitch_prev;
    int    glitches_rej;
    unsigned short vt_ring[13];
    int    vt_n;
    int    vt_pos;
    unsigned char  ring_pwm[45];
    unsigned short ring_t[45];
    int    ring_n;
    int    ring_pos;
    int    ig_ant;
    int    empurrao_s;
    int    sat_teto_s;
    int    pi_ativo;
    double pi_integ;
    int    pi_pwm_floor;
    int    pi_dn_cd;
    int    caixa_ligada;
    int    modo_ant;
} dfan_emg_st_t;

typedef void (*dfan_emerg_step_fn_t)(dfan_emg_st_t *st, const dfan_emg_cfg_t *cfg,
                                     const dfan_emg_in_t *in, dfan_emg_out_t *out);

typedef struct {
    const char          *nome;
    const char          *desc;
    unsigned int         flags;
    int                  prio;
    dfan_emerg_step_fn_t step_fn;
} dfan_emerg_desc_t;

static double demg_abs_d(double x) { return (x < 0.0) ? -x : x; }
static int    demg_clamp_i(int v, int lo, int hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }
static double demg_clamp_d(double v, double lo, double hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }

static void dfan_emg_init(dfan_emg_st_t *st) {
    int i;
    if (!st) return;
    st->init             = 0;
    st->estagio          = 0;
    st->flags            = 0U;
    st->cnt_f12          = 0;
    st->val_ok           = 0;
    st->cnt_rec          = 0;
    st->aviso_cd         = 0;
    st->pos_cd           = 0;
    st->t_ent            = 0.0;
    st->pwm_ent          = 0;
    st->fator            = 0.0;
    st->pct_lim          = 45.0;
    st->ult_pwm          = 72;
    st->ult_v            = 0.0;
    st->ult_e            = 0.0;
    st->s2_ativo         = 0;
    st->s2_pwm           = 72;
    st->s2_cd            = 0;
    st->hist_estavel     = 0;
    st->sim_alivio_ativo = 0;
    st->dcnt_desl        = 0;
    st->tprev_desl       = 0.0;
    st->prev_t1          = 0.0;
    st->prev_t2          = 0.0;
    st->prev_ok          = 0;
    st->glitch_prev      = 0;
    st->glitches_rej     = 0;
    for (i = 0; i < 13; i++) st->vt_ring[i] = 0U;
    st->vt_n             = 0;
    st->vt_pos           = 0;
    for (i = 0; i < 45; i++) { st->ring_pwm[i] = 0U; st->ring_t[i] = 0U; }
    st->ring_n           = 0;
    st->ring_pos         = 0;
    st->ig_ant           = -1;
    st->empurrao_s       = 0;
    st->sat_teto_s       = 0;
    st->pi_ativo         = 0;
    st->pi_integ         = 64.0;
    st->pi_pwm_floor     = (int)MIN_FANSPEED_8BIT;
    st->pi_dn_cd         = 0;
    st->caixa_ligada     = 0;
    st->modo_ant         = 0;
}

static void dfan_emg_out_zero(dfan_emg_out_t *out) {
    if (!out) return;
    out->pwm_out      = -1;
    out->pwm_desejado = -1;
    out->estagio      = 0;
    out->flags        = 0U;
    out->fator        = 0.0;
    out->v_obs        = 0.0;
    out->force_auto   = 0;
    out->precorte     = 0;
    out->glitch_rej   = 0;
    out->liga_caixa   = 0;
    out->encerrou     = 0;
    out->show_popup   = 0;
    out->req_desl     = 0;
    out->sim_alivio   = 0;
    out->motivo       = "OK";
}

static int demg_rampa_step(int pwm_cur, int teto_max, double v_dom, double tmax, double t_desl_ref) {
    int pmin = (int)MIN_FANSPEED_8BIT;
    int cap = (teto_max > pmin && teto_max <= 166) ? teto_max : 166;
    int p = (pwm_cur < pmin) ? pmin : pwm_cur;
    if (p > cap) return cap;
    if (v_dom < -0.15 && tmax < t_desl_ref - 1.0) return p;
    p += 2;
    if (p > cap) p = cap;
    return p;
}

static void dfan_ebase_ref_unused(void) {
    (void)demg_abs_d; (void)demg_clamp_i; (void)demg_clamp_d;
    (void)dfan_emg_init; (void)dfan_emg_out_zero; (void)demg_rampa_step;
    (void)dfan_ebase_ref_unused;
}

#endif /* DFAN_EBASE_H */
