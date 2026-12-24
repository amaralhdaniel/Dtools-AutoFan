/* ============================================================================
 * dfan_diag.h - Guarda de Patamares (P0..P6) + Teto Eletrico Seguro (65.1%)
 *               + Diagnostico Acumulado AUTOFAN_DIAG.txt (RAM estatica, 0 malloc)
 * 100% independente de libc/stdio; compativel com C89/gnu99 (PS3 SDK e GCC).
 * ============================================================================ */
#ifndef DFAN_DIAG_H
#define DFAN_DIAG_H

#ifndef MIN_FANSPEED_8BIT
#define MIN_FANSPEED_8BIT      (0x33) /* fallback isolado: 20.0% (51 PWM) */
#endif
#ifndef AFL_EMG_TETO_PWM
#define AFL_EMG_TETO_PWM       166  /* 0xA6 = 65.1%: teto eletrico seguro no Auto e 0-engines */
#endif
#ifndef AFL_EMG_RAMPA_STEP
#define AFL_EMG_RAMPA_STEP     2    /* +2 PWM/s em rampa gradual de emergencia */
#endif

#define AFL_PAT_COUNT          7
#define AFL_PAT_OK             0    /* movimento permitido no mesmo patamar ou autorizado */
#define AFL_PAT_HOLD_BOUND     1    /* transicao adjacente: estaciona 1 tick na fronteira (nao e erro) */
#define AFL_PAT_JUMP_BLOQ      2    /* salto ilegal >= 2 patamares bloqueado na fronteira */
#define AFL_PAT_FORCE_RESET    3    /* 3x saltos ilegais consecutivos: forcar reset fresco do engine */

static const int afl_pat_piso[AFL_PAT_COUNT] = { (int)MIN_FANSPEED_8BIT,  64,  87,  94, 107, 125, 145 };
static const int afl_pat_teto[AFL_PAT_COUNT] = {  64,  87,  94, 107, 125, 145, AFL_EMG_TETO_PWM };

typedef struct {
    int err_seq;         /* saltos ilegais consecutivos do engine */
    int autoriza_ticks;  /* janela de ticks autorizados (boot/troca alvo/engine/modo/reset) */
    int last_k_from;
    int last_k_to;
} afl_pat_guarda_st_t;

static void afl_pat_guarda_init(afl_pat_guarda_st_t *g) {
    if (!g) return;
    g->err_seq        = 0;
    g->autoriza_ticks = 2;
    g->last_k_from    = 0;
    g->last_k_to      = 0;
}

/* Bandas assimetricas nas fronteiras para que passos +1/-1 atraves de 64/87/94/107/125/145 sejam 100% transparentes */
static int afl_pat_band_up_cur(int pwm) {
    int k;
    for (k = 0; k < AFL_PAT_COUNT - 1; k++) {
        if (pwm < afl_pat_teto[k]) return k;
    }
    return AFL_PAT_COUNT - 1;
}

static int afl_pat_band_up_req(int pwm) {
    int k;
    for (k = 0; k < AFL_PAT_COUNT - 1; k++) {
        if (pwm <= afl_pat_teto[k]) return k;
    }
    return AFL_PAT_COUNT - 1;
}

static int afl_pat_band_dn_cur(int pwm) {
    int k;
    for (k = 0; k < AFL_PAT_COUNT - 1; k++) {
        if (pwm <= afl_pat_teto[k]) return k;
    }
    return AFL_PAT_COUNT - 1;
}

static int afl_pat_band_dn_req(int pwm) {
    int k;
    for (k = 0; k < AFL_PAT_COUNT - 1; k++) {
        if (pwm < afl_pat_teto[k]) return k;
    }
    return AFL_PAT_COUNT - 1;
}

/* Rampa gradual de emergencia (+2 PWM/s ate teto eletrico seguro 166 / 65.1%):
 * pausa a subida se a temperatura ja estiver cedendo (v_dom < -0.15 C/min e tmax < 82.0 C). */
static int afl_emg_rampa_segura(int pwm_cur, int teto_max, double v_dom, double tmax) {
    int p = pwm_cur;
    int pmin = (int)MIN_FANSPEED_8BIT;
    int cap = (teto_max > pmin && teto_max <= AFL_EMG_TETO_PWM) ? teto_max : AFL_EMG_TETO_PWM;
    if (p < pmin) p = pmin;
    if (p > cap) return cap;
    if (v_dom < -0.15 && tmax < 82.0) return p;
    p += AFL_EMG_RAMPA_STEP;
    if (p > cap) p = cap;
    return p;
}

/* Supervisiona cada saida do engine no modo AutoFan:
 * - Limita teto eletrico absoluto em AFL_EMG_TETO_PWM (166 / 65.1% / 0xA6)
 * - Transicao adjacente (k -> k+/-1): toca primeiro o teto/piso do patamar atual (1 tick)
 * - Salto ilegal (|j - k| >= 2 fora de excecoes autorizadas): bloqueia na fronteira e conta err_seq
 * - 3x saltos ilegais seguidos: solicita reset fresco do engine (AFL_PAT_FORCE_RESET). */
static int afl_pat_guarda_passo(afl_pat_guarda_st_t *g, int pwm_cur, int pwm_req,
                                int fmin, int fmax_auto, int autorizado,
                                int *k_from_o, int *k_to_o, int *acao_o) {
    int lo = (fmin >= (int)MIN_FANSPEED_8BIT) ? fmin : (int)MIN_FANSPEED_8BIT;
    int hi = (fmax_auto > 0 && fmax_auto <= 255) ? fmax_auto : AFL_EMG_TETO_PWM;
    int cur, req, k, j, out;
    int acao = AFL_PAT_OK;

    if (hi < lo) hi = lo;
    cur = (pwm_cur < lo) ? lo : ((pwm_cur > hi) ? hi : pwm_cur);
    req = (pwm_req < lo) ? lo : ((pwm_req > hi) ? hi : pwm_req);

    if (k_from_o) *k_from_o = afl_pat_band_up_req(cur);
    if (k_to_o)   *k_to_o   = afl_pat_band_up_req(req);

    if (autorizado || (g && g->autoriza_ticks > 0)) {
        if (g) {
            if (g->autoriza_ticks > 0) g->autoriza_ticks--;
            g->err_seq = 0;
        }
        if (acao_o) *acao_o = AFL_PAT_OK;
        return req;
    }

    if (req == cur) {
        if (g) g->err_seq = 0;
        if (acao_o) *acao_o = AFL_PAT_OK;
        return cur;
    }

    if (req > cur) {
        k = afl_pat_band_up_cur(cur);
        j = afl_pat_band_up_req(req);
        if (k_from_o) *k_from_o = k;
        if (k_to_o)   *k_to_o   = j;
        if (j <= k) {
            out  = req;
            acao = AFL_PAT_OK;
            if (g) g->err_seq = 0;
        } else if (j == k + 1) {
            out  = (afl_pat_teto[k] < hi) ? afl_pat_teto[k] : hi;
            if (out < cur) out = cur;
            acao = AFL_PAT_HOLD_BOUND;
            if (g) g->err_seq = 0;
        } else {
            out  = (afl_pat_teto[k] < hi) ? afl_pat_teto[k] : hi;
            if (out < cur) out = cur;
            acao = AFL_PAT_JUMP_BLOQ;
            if (g) {
                g->err_seq++;
                g->last_k_from = k;
                g->last_k_to   = j;
                if (g->err_seq >= 3) {
                    acao = AFL_PAT_FORCE_RESET;
                    g->err_seq = 0;
                    g->autoriza_ticks = 2;
                }
            }
        }
    } else {
        k = afl_pat_band_dn_cur(cur);
        j = afl_pat_band_dn_req(req);
        if (k_from_o) *k_from_o = k;
        if (k_to_o)   *k_to_o   = j;
        if (j >= k) {
            out  = req;
            acao = AFL_PAT_OK;
            if (g) g->err_seq = 0;
        } else if (j == k - 1) {
            out  = (afl_pat_piso[k] > lo) ? afl_pat_piso[k] : lo;
            if (out > cur) out = cur;
            acao = AFL_PAT_HOLD_BOUND;
            if (g) g->err_seq = 0;
        } else {
            out  = (afl_pat_piso[k] > lo) ? afl_pat_piso[k] : lo;
            if (out > cur) out = cur;
            acao = AFL_PAT_JUMP_BLOQ;
            if (g) {
                g->err_seq++;
                g->last_k_from = k;
                g->last_k_to   = j;
                if (g->err_seq >= 3) {
                    acao = AFL_PAT_FORCE_RESET;
                    g->err_seq = 0;
                    g->autoriza_ticks = 2;
                }
            }
        }
    }

    if (out < lo) out = lo;
    if (out > hi) out = hi;
    if (acao_o) *acao_o = acao;
    return out;
}

/* ============================================================================
 * Diagnostico Estruturado AUTOFAN_DIAG.txt (100% RAM estatica, zero malloc)
 * ============================================================================ */
#define AFL_DIAG_MAX_SLOTS     8
#define AFL_DIAG_RING_MAX      16
#define AFL_DIAG_LINE_CAP      80
#define AFL_DIAG_FLUSH_MIN_S   30U   /* taxa max de gravacao em disco p/ eventos de runtime */
#define AFL_DIAG_UI_DEB_S      3U    /* debounce em jogo p/ eventos de UI */

#define AFL_DM_SESSAO          0
#define AFL_DM_PULO            1
#define AFL_DM_RESET_ENG       2
#define AFL_DM_RESET_GD        3
#define AFL_DM_ALERTA_E1       4
#define AFL_DM_EMERG_E2        5
#define AFL_DM_CORTE_83        6
#define AFL_DM_FALHA_SENS      7
#define AFL_DM_SB_ERR          8
#define AFL_DM_LIDO_FIX        9

typedef struct {
    char         nome[16];
    char         ultimo[20];
    unsigned int sessoes;
    unsigned int seg_uso;
    unsigned int pulos_pat;
    unsigned int resets_eng;
    unsigned int resets_gd;
    unsigned int alertas_e1;
    unsigned int emerg_e2;
    unsigned int cortes_83;
    unsigned int falha_sens;
    unsigned int sb_err;
    unsigned int lido_fix;
} afl_diag_slot_t;

typedef struct {
    afl_diag_slot_t slots[AFL_DIAG_MAX_SLOTS];
    int             n_slots;
    char            ring[AFL_DIAG_RING_MAX][AFL_DIAG_LINE_CAP];
    int             ring_head;   /* proximo indice de escrita */
    int             ring_cnt;    /* total armazenado (0..AFL_DIAG_RING_MAX) */
    int             dirty;       /* 0 = limpo, 1 = runtime pendente, 2 = UI/critico pendente */
    unsigned int    last_flush_s;
    int             carregado;
} afl_diag_st_t;

static void afl_diag_cpy(char *dst, int cap, const char *src) {
    int i = 0;
    if (!dst || cap <= 0) return;
    if (src) {
        while (src[i] && i < cap - 1) { dst[i] = src[i]; i++; }
    }
    dst[i] = 0;
}

static int afl_diag_eq(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (*a != *b) return 0;
        a++; b++;
    }
    return (*a == 0 && *b == 0) ? 1 : 0;
}

static void afl_diag_putc(char *out, int cap, int *pos, char c) {
    if (*pos < cap - 1) out[(*pos)++] = c;
}

static void afl_diag_puts(char *out, int cap, int *pos, const char *s, int max_n) {
    int i = 0;
    if (!s) return;
    while (s[i] && (max_n <= 0 || i < max_n)) {
        char c = s[i++];
        if (c == '\r' || c == '\n') c = ' ';
        afl_diag_putc(out, cap, pos, c);
    }
}

static void afl_diag_puts_raw(char *out, int cap, int *pos, const char *s) {
    if (!s) return;
    while (*s) afl_diag_putc(out, cap, pos, *s++);
}

static void afl_diag_puts_pad(char *out, int cap, int *pos, const char *s, int min_w, int max_w) {
    int n = 0;
    if (s) {
        while (s[n] && (max_w <= 0 || n < max_w)) {
            char c = s[n++];
            if (c == '\r' || c == '\n') c = ' ';
            afl_diag_putc(out, cap, pos, c);
        }
    }
    while (n < min_w) { afl_diag_putc(out, cap, pos, ' '); n++; }
}

static void afl_diag_putu(char *out, int cap, int *pos, unsigned int v, int pad0) {
    char tmp[16];
    int n = 0;
    if (v == 0U) {
        tmp[n++] = '0';
    } else {
        while (v > 0U && n < 15) {
            tmp[n++] = (char)('0' + (v % 10U));
            v /= 10U;
        }
    }
    while (n < pad0 && n < 15) tmp[n++] = '0';
    while (n > 0) afl_diag_putc(out, cap, pos, tmp[--n]);
}

static unsigned int afl_diag_parse_u(const char *s) {
    unsigned int v = 0;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') s++;
    while (*s >= '0' && *s <= '9') {
        v = v * 10U + (unsigned int)(*s - '0');
        s++;
    }
    return v;
}

static unsigned int afl_diag_parse_horas_seg(const char *s) {
    unsigned int hi = 0, hd = 0;
    if (!s) return 0;
    while (*s == ' ' || *s == '\t') s++;
    while (*s >= '0' && *s <= '9') { hi = hi * 10U + (unsigned int)(*s - '0'); s++; }
    if (*s == '.' || *s == ',') {
        s++;
        if (*s >= '0' && *s <= '9') hd = (unsigned int)(*s - '0');
    }
    return hi * 3600U + hd * 360U;
}

static void afl_diag_init(afl_diag_st_t *d) {
    int i;
    if (!d) return;
    d->n_slots      = 0;
    d->ring_head    = 0;
    d->ring_cnt     = 0;
    d->dirty        = 0;
    d->last_flush_s = 0;
    d->carregado    = 0;
    for (i = 0; i < AFL_DIAG_MAX_SLOTS; i++) {
        d->slots[i].nome[0]   = 0;
        d->slots[i].ultimo[0] = 0;
        d->slots[i].sessoes = d->slots[i].seg_uso = d->slots[i].pulos_pat = 0;
        d->slots[i].resets_eng = d->slots[i].resets_gd = d->slots[i].alertas_e1 = 0;
        d->slots[i].emerg_e2 = d->slots[i].cortes_83 = d->slots[i].falha_sens = 0;
        d->slots[i].sb_err = d->slots[i].lido_fix = 0;
    }
    for (i = 0; i < AFL_DIAG_RING_MAX; i++) d->ring[i][0] = 0;
    afl_diag_cpy(d->slots[0].nome, (int)sizeof(d->slots[0].nome), "BASE");
    afl_diag_cpy(d->slots[0].ultimo, (int)sizeof(d->slots[0].ultimo), "-");
    d->n_slots = 1;
}

static int afl_diag_find_or_add(afl_diag_st_t *d, const char *nome) {
    int i;
    const char *nm = (nome && nome[0]) ? nome : "BASE";
    if (!d) return -1;
    for (i = 0; i < d->n_slots; i++) {
        if (afl_diag_eq(d->slots[i].nome, nm)) return i;
    }
    if (d->n_slots >= AFL_DIAG_MAX_SLOTS) return 0;
    i = d->n_slots++;
    afl_diag_cpy(d->slots[i].nome, (int)sizeof(d->slots[i].nome), nm);
    afl_diag_cpy(d->slots[i].ultimo, (int)sizeof(d->slots[i].ultimo), "-");
    d->slots[i].sessoes = d->slots[i].seg_uso = d->slots[i].pulos_pat = 0;
    d->slots[i].resets_eng = d->slots[i].resets_gd = d->slots[i].alertas_e1 = 0;
    d->slots[i].emerg_e2 = d->slots[i].cortes_83 = d->slots[i].falha_sens = 0;
    d->slots[i].sb_err = d->slots[i].lido_fix = 0;
    return i;
}

static const char *afl_diag_status_slot(const afl_diag_slot_t *s) {
    if (!s) return "OK";
    if (s->pulos_pat >= 8U || s->resets_gd >= 5U || s->cortes_83 >= 2U) return "DESCARTAR";
    if (s->pulos_pat >= 3U || s->resets_gd >= 2U || s->resets_eng >= 4U || s->emerg_e2 >= 2U) return "REVISAR";
    return "OK";
}

static void afl_diag_touch(afl_diag_st_t *d, const char *nome, const char *ts_hm) {
    int idx = afl_diag_find_or_add(d, nome);
    if (idx < 0) return;
    if (ts_hm && ts_hm[0])
        afl_diag_cpy(d->slots[idx].ultimo, (int)sizeof(d->slots[idx].ultimo), ts_hm);
}

static void afl_diag_inc(afl_diag_st_t *d, const char *nome, int metrica, const char *ts_hm) {
    int idx = afl_diag_find_or_add(d, nome);
    afl_diag_slot_t *s;
    if (idx < 0) return;
    s = &d->slots[idx];
    switch (metrica) {
        case AFL_DM_SESSAO:     s->sessoes++;    break;
        case AFL_DM_PULO:       s->pulos_pat++;  break;
        case AFL_DM_RESET_ENG:  s->resets_eng++; break;
        case AFL_DM_RESET_GD:   s->resets_gd++;  break;
        case AFL_DM_ALERTA_E1:  s->alertas_e1++; break;
        case AFL_DM_EMERG_E2:   s->emerg_e2++;   break;
        case AFL_DM_CORTE_83:   s->cortes_83++;  break;
        case AFL_DM_FALHA_SENS: s->falha_sens++; break;
        case AFL_DM_SB_ERR:     s->sb_err++;     break;
        case AFL_DM_LIDO_FIX:   s->lido_fix++;   break;
        default: break;
    }
    if (ts_hm && ts_hm[0]) afl_diag_cpy(s->ultimo, (int)sizeof(s->ultimo), ts_hm);
    if (d->dirty < 1) d->dirty = 1;
}

static void afl_diag_tick_uso(afl_diag_st_t *d, const char *nome, unsigned int seg_add) {
    int idx;
    if (!d || seg_add == 0U) return;
    idx = afl_diag_find_or_add(d, nome);
    if (idx >= 0) d->slots[idx].seg_uso += seg_add;
}

static void afl_diag_push_linha(afl_diag_st_t *d, const char *linha, int prio_dirty) {
    if (!d || !linha || !linha[0]) return;
    afl_diag_cpy(d->ring[d->ring_head], AFL_DIAG_LINE_CAP, linha);
    d->ring_head = (d->ring_head + 1) % AFL_DIAG_RING_MAX;
    if (d->ring_cnt < AFL_DIAG_RING_MAX) d->ring_cnt++;
    if (prio_dirty > d->dirty) d->dirty = prio_dirty;
}

static void afl_diag_add_ev(afl_diag_st_t *d, const char *data, const char *hora,
                            unsigned int up_s, char modo, const char *alvo,
                            const char *tipo, const char *det, int critico) {
    char ln[AFL_DIAG_LINE_CAP];
    char hm[20];
    int p = 0, hp = 0;
    const char *a  = (alvo && alvo[0]) ? alvo : "BASE";
    const char *t  = (tipo && tipo[0]) ? tipo : "EV";
    const char *s  = (det && det[0]) ? det : "-";
    const char *dt = (data && data[0]) ? data : "0000-00-00";
    const char *hr = (hora && hora[0]) ? hora : "00:00:00";
    if (!d) return;

    afl_diag_puts(hm, (int)sizeof(hm), &hp, dt, 10);
    afl_diag_putc(hm, (int)sizeof(hm), &hp, ' ');
    afl_diag_puts(hm, (int)sizeof(hm), &hp, hr, 5);
    hm[hp] = 0;
    afl_diag_touch(d, a, hm);

    afl_diag_puts(ln, (int)sizeof(ln), &p, dt, 10);
    afl_diag_putc(ln, (int)sizeof(ln), &p, ' ');
    afl_diag_puts(ln, (int)sizeof(ln), &p, hr, 8);
    afl_diag_puts(ln, (int)sizeof(ln), &p, " | up=", 0);
    afl_diag_putu(ln, (int)sizeof(ln), &p, up_s, 5);
    afl_diag_puts(ln, (int)sizeof(ln), &p, " | ", 0);
    afl_diag_putc(ln, (int)sizeof(ln), &p, modo ? modo : '-');
    afl_diag_puts(ln, (int)sizeof(ln), &p, " | ", 0);
    afl_diag_puts_pad(ln, (int)sizeof(ln), &p, a, 4, 12);
    afl_diag_puts(ln, (int)sizeof(ln), &p, " | ", 0);
    afl_diag_puts_pad(ln, (int)sizeof(ln), &p, t, 13, 14);
    afl_diag_puts(ln, (int)sizeof(ln), &p, " | ", 0);
    afl_diag_puts(ln, (int)sizeof(ln), &p, s, 0);
    ln[p] = 0;
    afl_diag_push_linha(d, ln, (critico >= 2) ? 2 : 1);
}

/* Decide se a janela de tempo e contexto permitem gravacao segura em disco */
static int afl_diag_pode_flush(const afl_diag_st_t *d, unsigned int up_s,
                               int em_jogo, int em_15s_ini, int forcar) {
    unsigned int min_s;
    if (!d) return 0;
    if (forcar) return d->dirty ? 1 : 0;
    if (!d->dirty) return 0;
    if (em_15s_ini) return 0;
    if (d->dirty >= 2 && !em_jogo) return 1;
    min_s = (d->dirty >= 2) ? AFL_DIAG_UI_DEB_S : AFL_DIAG_FLUSH_MIN_S;
    if (d->last_flush_s == 0U || up_s < d->last_flush_s || (up_s - d->last_flush_s) >= min_s)
        return 1;
    return 0;
}

static int afl_diag_format(const afl_diag_st_t *d, char *out, int cap) {
    int pos = 0, i;
    if (!d || !out || cap < 256) return 0;
    afl_diag_puts_raw(out, cap, &pos,
        "# AUTOFAN_DIAG.txt - Resumo acumulado de saude (BASE + Engines) | ps3-DTOOLS r18\r\n"
        "# Status: OK | REVISAR (>=3 pulos, >=2 resets_gd/emerg_e2, >=4 resets_eng) | DESCARTAR (>=8 pulos, >=5 resets_gd, >=2 cortes_83)\r\n"
        "[PLACAR]\r\n"
        "alvo;sessoes;horas;pulos_pat;resets_eng;resets_gd;alertas_e1;emerg_e2;cortes_83;falha_sens;sb_err;lido_fix;status;ultimo_uso\r\n");

    for (i = 0; i < d->n_slots && pos < cap - 96; i++) {
        const afl_diag_slot_t *s = &d->slots[i];
        unsigned int h10 = (s->seg_uso + 180U) / 360U;
        afl_diag_puts(out, cap, &pos, s->nome, 15);        afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->sessoes, 0);      afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, h10 / 10U, 0);       afl_diag_putc(out, cap, &pos, '.');
        afl_diag_putu(out, cap, &pos, h10 % 10U, 0);       afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->pulos_pat, 0);    afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->resets_eng, 0);   afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->resets_gd, 0);    afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->alertas_e1, 0);   afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->emerg_e2, 0);     afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->cortes_83, 0);    afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->falha_sens, 0);   afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->sb_err, 0);       afl_diag_putc(out, cap, &pos, ';');
        afl_diag_putu(out, cap, &pos, s->lido_fix, 0);     afl_diag_putc(out, cap, &pos, ';');
        afl_diag_puts(out, cap, &pos, afl_diag_status_slot(s), 12); afl_diag_putc(out, cap, &pos, ';');
        afl_diag_puts(out, cap, &pos, s->ultimo[0] ? s->ultimo : "-", 19);
        afl_diag_puts_raw(out, cap, &pos, "\r\n");
    }

    afl_diag_puts_raw(out, cap, &pos, "\r\n[ULTIMOS_EVENTOS]\r\n");

    for (i = 0; i < d->ring_cnt && pos < cap - 128; i++) {
        int ridx = (d->ring_head - 1 - i + AFL_DIAG_RING_MAX) % AFL_DIAG_RING_MAX;
        afl_diag_puts(out, cap, &pos, d->ring[ridx], AFL_DIAG_LINE_CAP - 1);
        afl_diag_puts_raw(out, cap, &pos, "\r\n");
    }
    out[pos] = 0;
    return pos;
}

static void afl_diag_parse(afl_diag_st_t *d, const char *buf) {
    int sec = 0;
    const char *p = buf;
    int n_ev = 0, i;
    if (!d || !buf) return;
    d->ring_head = 0;
    d->ring_cnt = 0;
    while (*p) {
        char line[160];
        int len = 0;
        while (*p && *p != '\r' && *p != '\n') {
            if (len < (int)sizeof(line) - 1) line[len++] = *p;
            p++;
        }
        while (*p == '\r' || *p == '\n') p++;
        line[len] = 0;
        if (!len || line[0] == '#') continue;
        if (afl_diag_eq(line, "[PLACAR]")) { sec = 1; continue; }
        if (afl_diag_eq(line, "[ULTIMOS_EVENTOS]")) { sec = 2; continue; }
        if (sec == 1) {
            char *f[14];
            int nf = 0;
            char *q = line;
            if (line[0] == 'a' && line[1] == 'l' && line[2] == 'v' && line[3] == 'o' && line[4] == ';') continue;
            f[nf++] = q;
            while (*q && nf < 14) {
                if (*q == ';') { *q = 0; f[nf++] = q + 1; }
                q++;
            }
            if (nf >= 12 && f[0][0]) {
                int idx = afl_diag_find_or_add(d, f[0]);
                if (idx >= 0) {
                    afl_diag_slot_t *s = &d->slots[idx];
                    s->sessoes    = afl_diag_parse_u(f[1]);
                    s->seg_uso    = afl_diag_parse_horas_seg(f[2]);
                    s->pulos_pat  = afl_diag_parse_u(f[3]);
                    s->resets_eng = afl_diag_parse_u(f[4]);
                    s->resets_gd  = afl_diag_parse_u(f[5]);
                    s->alertas_e1 = afl_diag_parse_u(f[6]);
                    s->emerg_e2   = afl_diag_parse_u(f[7]);
                    s->cortes_83  = afl_diag_parse_u(f[8]);
                    s->falha_sens = afl_diag_parse_u(f[9]);
                    s->sb_err     = afl_diag_parse_u(f[10]);
                    s->lido_fix   = afl_diag_parse_u(f[11]);
                    if (nf >= 14 && f[13][0])
                        afl_diag_cpy(s->ultimo, (int)sizeof(s->ultimo), f[13]);
                }
            }
        } else if (sec == 2) {
            if (n_ev < AFL_DIAG_RING_MAX) {
                afl_diag_cpy(d->ring[n_ev], AFL_DIAG_LINE_CAP, line);
                n_ev++;
            }
        }
    }
    /* Arquivo guarda eventos do mais recente para o mais antigo: inverte in-place (0 stack extra) */
    for (i = 0; i < n_ev / 2; i++) {
        char swp[AFL_DIAG_LINE_CAP];
        int j = n_ev - 1 - i;
        afl_diag_cpy(swp, AFL_DIAG_LINE_CAP, d->ring[i]);
        afl_diag_cpy(d->ring[i], AFL_DIAG_LINE_CAP, d->ring[j]);
        afl_diag_cpy(d->ring[j], AFL_DIAG_LINE_CAP, swp);
    }
    d->ring_cnt = n_ev;
    d->ring_head  = n_ev % AFL_DIAG_RING_MAX;
    d->dirty = 0;
    d->carregado = 1;
}


/* ============================================================================
 * Observador Passivo SOAK BASE (Fase 3 - Nova Linear Adaptativa pela Southbridge)
 * Span auto-adaptavel [15..24 C] + convergencia por plato (EMA rapida vs. lenta)
 * + trava anti-regressao contra resfriamento momentaneo da SB por vento de jogo.
 * ============================================================================ */
typedef struct {
    int    valido;     /* 1 = ao menos 1 leitura valida de SB nesta sessao */
    int    soak_pct;   /* -1 = indisponivel, 0..100 = percentual de soak do chassi */
    double sb0;        /* referencia fria de boot (ou 30.0 C em boot morno >= 38 C) */
    double sb_base;    /* EMA rapida da SB (alpha=0.35 por leitura ~12 s) */
    double sb_slow;    /* EMA lenta da SB (alpha=0.08) para deteccao de plato */
    double sb_peak;    /* pico de sb_base na sessao (guarda anti-regressao) */
    double sb_span;    /* span adaptativo [15.0 .. 24.0] C (22.5 C em boot morno) */
    double u_hold;     /* memoria monotona suave com alivio somente em queda real */
    double u_soak;     /* 0.0 .. 1.0 */
    double excess_c;   /* excesso acima do teto normal min(sb0 + 28.0, 55.0) */
    int    warm_boot;  /* 1 = sessao iniciou com SB >= 38.0 C */
    int    calm_cnt;   /* leituras consecutivas em plato (|sb_base - sb_slow| <= 0.15 C) */
    int    cool_cnt;   /* leituras consecutivas >= 4.0 C abaixo de sb_peak */
} afl_soak_st_t;

static void afl_soak_init(afl_soak_st_t *s) {
    if (!s) return;
    s->valido    = 0;
    s->soak_pct  = -1;
    s->sb0       = 0.0;
    s->sb_base   = 0.0;
    s->sb_slow   = 0.0;
    s->sb_peak   = 0.0;
    s->sb_span   = 22.5;
    s->u_hold    = 0.0;
    s->u_soak    = 0.0;
    s->excess_c  = 0.0;
    s->warm_boot = 0;
    s->calm_cnt  = 0;
    s->cool_cnt  = 0;
}

static void afl_soak_invalida(afl_soak_st_t *s) {
    if (!s) return;
    s->valido    = 0;
    s->soak_pct  = -1;
    s->u_hold    = 0.0;
    s->u_soak    = 0.0;
    s->excess_c  = 0.0;
    s->calm_cnt  = 0;
    s->cool_cnt  = 0;
}

static void afl_soak_atualiza(afl_soak_st_t *s, double sb_c) {
    double span, rise, u_raw, diff_fs, u, lim_hi;
    if (!s) return;
    if (!(sb_c == sb_c) || sb_c < 10.0 || sb_c > 95.0) return;
    if (!s->valido) {
        s->valido = 1;
        if (sb_c < 38.0) {
            s->warm_boot = 0;
            s->sb0       = sb_c;
            span         = 52.5 - sb_c;
            if (span < 15.0) span = 15.0;
            if (span > 24.0) span = 24.0;
            s->sb_span   = span;
        } else {
            s->warm_boot = 1;
            s->sb0       = 30.0;
            s->sb_span   = 22.5;
        }
        s->sb_base  = sb_c;
        s->sb_slow  = sb_c;
        s->sb_peak  = sb_c;
        s->calm_cnt = 0;
        s->cool_cnt = 0;
        u = (s->sb_base - s->sb0) / s->sb_span;
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
        s->u_hold   = u;
        s->u_soak   = u;
        s->soak_pct = (int)(u * 100.0 + 0.5);
        lim_hi = s->sb0 + 28.0;
        if (lim_hi > 55.0) lim_hi = 55.0;
        s->excess_c = (sb_c > lim_hi) ? (sb_c - lim_hi) : 0.0;
        return;
    }

    if (!s->warm_boot && sb_c < s->sb0 && sb_c >= 15.0) {
        s->sb0 = sb_c;
        span   = 52.5 - s->sb0;
        if (span < 15.0) span = 15.0;
        if (span > 24.0) span = 24.0;
        s->sb_span = span;
    }

    s->sb_base = s->sb_base + 0.35 * (sb_c - s->sb_base);
    s->sb_slow = s->sb_slow + 0.08 * (sb_c - s->sb_slow);
    if (s->sb_base > s->sb_peak) {
        s->sb_peak  = s->sb_base;
        s->cool_cnt = 0;
    }

    span = (s->sb_span >= 15.0) ? s->sb_span : 15.0;
    rise = s->sb_base - s->sb0;
    u_raw = rise / span;
    if (u_raw < 0.0) u_raw = 0.0;
    if (u_raw > 1.0) u_raw = 1.0;

    if (u_raw > s->u_hold) {
        s->u_hold   = u_raw;
        s->cool_cnt = 0;
    }

    diff_fs = s->sb_base - s->sb_slow;
    if (diff_fs < 0.0) diff_fs = -diff_fs;
    if (diff_fs <= 0.15 && (rise >= 10.0 || (s->warm_boot && s->sb_base >= 44.0))) {
        if (s->calm_cnt < 100) s->calm_cnt++;
    } else {
        s->calm_cnt = 0;
    }

    if (s->calm_cnt >= 10 && s->u_hold < 1.0) {
        s->u_hold += 0.06;
        if (s->u_hold > 1.0) s->u_hold = 1.0;
        s->cool_cnt = 0;
    } else if ((s->sb_peak - s->sb_base) >= 4.0 && u_raw < s->u_hold) {
        s->cool_cnt++;
        if (s->cool_cnt >= 15) {
            s->cool_cnt = 0;
            s->u_hold  -= 0.05;
            if (s->u_hold < u_raw) s->u_hold = u_raw;
            s->sb_peak  = s->sb_base + 3.5;
        }
    } else {
        s->cool_cnt = 0;
    }

    u = (u_raw > s->u_hold) ? u_raw : s->u_hold;
    if (u < 0.0) u = 0.0;
    if (u > 1.0) u = 1.0;
    s->u_soak   = u;
    s->soak_pct = (int)(u * 100.0 + 0.5);
    lim_hi = s->sb0 + 28.0;
    if (lim_hi > 55.0) lim_hi = 55.0;
    s->excess_c = (sb_c > lim_hi) ? (sb_c - lim_hi) : 0.0;
}


/* ============================================================================
 * Piso Variavel (Fase 4 - Fixo / SB Puro C2 / SB + 20s C3 / Boost)
 * ============================================================================ */
#define AFL_PISO_M_FIXO        0
#define AFL_PISO_M_SB_C2       1   /* padrao de fabrica: SB Puro (C2) */
#define AFL_PISO_M_SB_C3       2   /* SB + 20s hold anti-queda (C3)   */
#define AFL_PISO_M_BOOST       3   /* delega ao Modo Boost (V515)     */
#define AFL_PISO_C3_HOLD_MS    20000U

typedef struct {
    int          init;
    int          pwm_cur;
    unsigned int hold_ms;
    int          ig_ant;
} afl_piso_st_t;

static void afl_piso_init(afl_piso_st_t *p) {
    if (!p) return;
    p->init    = 0;
    p->pwm_cur = (int)MIN_FANSPEED_8BIT;
    p->hold_ms = 0U;
    p->ig_ant  = 0;
}

static int afl_piso_passo(afl_piso_st_t *p, int modo, int piso_ref_pwm,
                          const afl_soak_st_t *soak, int fmin, int fmax_auto,
                          int em_jogo, unsigned int dt_ms) {
    int lo = (fmin >= (int)MIN_FANSPEED_8BIT) ? fmin : (int)MIN_FANSPEED_8BIT;
    int hi = (fmax_auto > lo && fmax_auto <= AFL_EMG_TETO_PWM) ? fmax_auto : AFL_EMG_TETO_PWM;
    int ref, tgt, out;
    unsigned int dms = (dt_ms > 0U && dt_ms <= 10000U) ? dt_ms : 1000U;

    if (hi < lo) hi = lo;
    ref = (piso_ref_pwm < lo) ? lo : ((piso_ref_pwm > hi) ? hi : piso_ref_pwm);

    /* Modo Boost: mantem piso estrutural livre em lo (teto de Boost controlado pelo engine) */
    if (modo == AFL_PISO_M_BOOST) {
        if (p) { p->init = 1; p->pwm_cur = lo; p->hold_ms = 0U; p->ig_ant = em_jogo; }
        return lo;
    }

    /* Modo Fixo: aplica piso literal escolhido pelo usuario */
    if (modo == AFL_PISO_M_FIXO) {
        if (p) { p->init = 1; p->pwm_cur = ref; p->hold_ms = 0U; p->ig_ant = em_jogo; }
        return ref;
    }

    /* Modos SB Puro (C2) e SB + 20s (C3): escala suavemente de lo (MIN_FANSPEED_8BIT) ate ref via SOAK BASE */
    if (soak && soak->valido) {
        double u = soak->u_soak;
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
        tgt = lo + (int)((double)(ref - lo) * u + 0.5);
    } else {
        /* Fallback seguro sem SB: assume piso nominal ref para nao sub-ventilar placa quente */
        tgt = ref;
    }
    if (tgt < lo) tgt = lo;
    if (tgt > hi) tgt = hi;

    if (!p || !p->init) {
        if (p) { p->init = 1; p->pwm_cur = tgt; p->hold_ms = 0U; p->ig_ant = em_jogo; }
        return tgt;
    }

    out = p->pwm_cur;
    if (out < lo) out = lo;
    if (out > hi) out = hi;

    if (em_jogo && !p->ig_ant) {
        /* Entrada em jogo no C3: zera contador de queda para nao aliviar nos primeiros 20s */
        p->hold_ms = 0U;
    }
    p->ig_ant = em_jogo;

    if (tgt > out) {
        /* Subida suave estrita +1 PWM por passada para zero salto na deriva do piso */
        out += 1;
        p->hold_ms = 0U;
    } else if (tgt < out) {
        if (modo == AFL_PISO_M_SB_C3) {
            p->hold_ms += dms;
            if (p->hold_ms >= AFL_PISO_C3_HOLD_MS) {
                out -= 1;
                p->hold_ms = 0U;
            }
        } else {
            /* C2 (SB Puro): alivio suave -1 PWM/passada sem tranco */
            out -= 1;
            p->hold_ms = 0U;
        }
    } else {
        p->hold_ms = 0U;
    }

    p->pwm_cur = out;
    return out;
}


/* ============================================================================
 * Alvo Variavel (SB) - Fase 5 (Opcao C padrao de fabrica + inibicao V515)
 * Slew estrito <= 0.25 C / 12 s para zero serra em fan_delta e zero reset.
 * ============================================================================ */
#define AFL_AV_STEP_C          0.25
#define AFL_AV_SLEW_MS         12000U
#define AFL_AV_XMB_MAX_DROP_C  2.00   /* ate -2.00 C na XMB em boot frio (soak 0%) */
#define AFL_AV_JOGO_MAX_DROP_C 1.00   /* ate -1.00 C em jogo em chassi frio        */

typedef struct {
    int          init;
    double       off_xmb_c;     /* offset vigente na XMB ([-2.00 .. 0.00] C) */
    double       off_jogo_c;    /* offset vigente em jogo ([-1.00 .. 0.00] C) */
    unsigned int acc_xmb_ms;
    unsigned int acc_jogo_ms;
} afl_alvo_var_st_t;

static void afl_alvo_var_init(afl_alvo_var_st_t *av) {
    if (!av) return;
    av->init        = 0;
    av->off_xmb_c   = 0.0;
    av->off_jogo_c  = 0.0;
    av->acc_xmb_ms  = 0U;
    av->acc_jogo_ms = 0U;
}

static double afl_av_q4(double v) {
    return (v >= 0.0) ? ((double)((int)(v * 4.0 + 0.5)) * 0.25)
                      : ((double)((int)(v * 4.0 - 0.5)) * 0.25);
}

static double afl_av_slew(double cur, double tgt, unsigned int *acc_ms, unsigned int dms) {
    double diff = tgt - cur;
    if (diff > -0.01 && diff < 0.01) {
        *acc_ms = 0U;
        return cur;
    }
    *acc_ms += dms;
    if (*acc_ms >= AFL_AV_SLEW_MS) {
        *acc_ms = 0U;
        if (diff > 0.0) cur += AFL_AV_STEP_C;
        else            cur -= AFL_AV_STEP_C;
        cur = afl_av_q4(cur);
    }
    return cur;
}

static void afl_alvo_var_passo(afl_alvo_var_st_t *av, int ativo, int inibe_dupla,
                               const afl_soak_st_t *soak, int em_jogo, unsigned int dt_ms,
                               double a_xmb_nom, double a_cell_nom, double a_rsx_nom,
                               double *a_xmb_out, double *a_cell_out, double *a_rsx_out) {
    unsigned int dms = (dt_ms > 0U && dt_ms <= 10000U) ? dt_ms : 1000U;
    double tgt_x = 0.0, tgt_j = 0.0;
    double ax, ac, ar;

    if (!av || !ativo || inibe_dupla) {
        if (av) {
            av->off_xmb_c   = 0.0;
            av->off_jogo_c  = 0.0;
            av->acc_xmb_ms  = 0U;
            av->acc_jogo_ms = 0U;
            av->init        = 1;
        }
        if (a_xmb_out)  *a_xmb_out  = a_xmb_nom;
        if (a_cell_out) *a_cell_out = a_cell_nom;
        if (a_rsx_out)  *a_rsx_out  = a_rsx_nom;
        return;
    }

    if (soak && soak->valido) {
        double u = soak->u_soak;
        if (u < 0.0) u = 0.0;
        if (u > 1.0) u = 1.0;
        tgt_x = afl_av_q4(-AFL_AV_XMB_MAX_DROP_C  * (1.0 - u));
        tgt_j = afl_av_q4(-AFL_AV_JOGO_MAX_DROP_C * (1.0 - u));
        if (tgt_x < -AFL_AV_XMB_MAX_DROP_C)  tgt_x = -AFL_AV_XMB_MAX_DROP_C;
        if (tgt_x > 0.0)                     tgt_x = 0.0;
        if (tgt_j < -AFL_AV_JOGO_MAX_DROP_C) tgt_j = -AFL_AV_JOGO_MAX_DROP_C;
        if (tgt_j > 0.0)                     tgt_j = 0.0;
    }

    if (!av->init) {
        av->init        = 1;
        av->off_xmb_c   = tgt_x;
        av->off_jogo_c  = tgt_j;
        av->acc_xmb_ms  = 0U;
        av->acc_jogo_ms = 0U;
    } else {
        av->off_xmb_c  = afl_av_slew(av->off_xmb_c,  tgt_x, &av->acc_xmb_ms,  dms);
        av->off_jogo_c = afl_av_slew(av->off_jogo_c, tgt_j, &av->acc_jogo_ms, dms);
    }

    (void)em_jogo;
    ax = a_xmb_nom  + av->off_xmb_c;
    ac = a_cell_nom + av->off_jogo_c;
    ar = a_rsx_nom  + av->off_jogo_c;
    if (ax < 50.0) ax = 50.0;
    if (ac < 50.0) ac = 50.0;
    if (ar < 50.0) ar = 50.0;

    if (a_xmb_out)  *a_xmb_out  = ax;
    if (a_cell_out) *a_cell_out = ac;
    if (a_rsx_out)  *a_rsx_out  = ar;
}

static void afl_diag_ref_unused(void) {
    (void)afl_pat_guarda_init; (void)afl_emg_rampa_segura; (void)afl_pat_guarda_passo;
    (void)afl_diag_init; (void)afl_diag_inc; (void)afl_diag_tick_uso;
    (void)afl_diag_add_ev; (void)afl_diag_pode_flush; (void)afl_diag_format;
    (void)afl_diag_parse; (void)afl_soak_init; (void)afl_soak_invalida; (void)afl_soak_atualiza; (void)afl_piso_init; (void)afl_piso_passo; (void)afl_alvo_var_init; (void)afl_alvo_var_passo; (void)afl_diag_ref_unused;
}

#endif /* DFAN_DIAG_H */
