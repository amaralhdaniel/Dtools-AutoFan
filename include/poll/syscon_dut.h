/* ============================================================================
 * syscon_dut.h - Carregador, Detector de Placa (IDPS) e Gerador de SYSCON_DUT_TABLES.txt
 * Projeto: ps3-DTOOLS Lite v5.6 (webMAN MOD 1.47.50d MOD)
 *
 * Funcao no controlador (camada INICIAL):
 *   1. Detecta a familia de placa-mae do console via LV2 syscall 870
 *      (sys_ss_get_console_id, bytes 6..7 = Product Sub Code do IDPS em big-endian:
 *      byte 6 = 0x00, byte 7 = codigo da placa 0x01..0x0F), de forma
 *      somente-leitura e segura no boot.
 *   2. Confere se o diretorio e o arquivo SYSCON_DUT_TABLES.txt existem em
 *      /dev_hdd0/plugins/LOG_TEMP/SYSCON_DUT_TABLES.txt; se ausente, cria-o
 *      automaticamente com "ativa=AUTO".
 *   3. Se "ativa=AUTO", carrega a tabela da placa detectada em DUT_REF_TABLE.
 *      Se "ativa=<PLACA>" for fixada manualmente pelo usuario, respeita o valor.
 *   4. Se a placa detectada ainda nao tiver dump descomentado no arquivo (ou se
 *      o arquivo estiver corrompido), ativa fallback seguro da COK-001 sem
 *      inventar tabelas nao verificadas e registra hw=<PLACA> no cabecalho.
 *
 * Compatibilidade: C89 e gnu99 (-Wall -Wextra -Werror -pedantic, 0 avisos).
 * Nao usa printf("%f"), nem math.h, nem alocacao dinamica.
 * ============================================================================ */
#ifndef AF_SYSCON_DUT_H
#define AF_SYSCON_DUT_H

#ifndef AFL_PLUGINS_DIR
#define AFL_PLUGINS_DIR "/dev_hdd0/plugins"
#endif

#ifndef AFL_SYSCON_DIR
#ifdef AFL_DIR
#define AFL_SYSCON_DIR  AFL_DIR
#else
#define AFL_SYSCON_DIR  "/dev_hdd0/plugins/LOG_TEMP"
#endif
#endif

#ifndef AFL_SYSCON_TBL
#define AFL_SYSCON_TBL  AFL_SYSCON_DIR "/SYSCON_DUT_TABLES.txt"
#endif

#define SDUT_MAX_PASSOS  16
#define SDUT_PLACA_PAD   "COK-001"
#define SDUT_ATIVA_AUTO  "AUTO"
#define SDUT_SC_GET_IDPS 870

/* Origem do carregamento (telemetria do LOG_TEMP.txt) */
#define SDUT_ORIG_FALLBACK 0  /* fallback COK-001 em RAM (erro de disco / tabela ausente) */
#define SDUT_ORIG_ARQUIVO  1  /* carregada de SYSCON_DUT_TABLES.txt (placa explicita) */
#define SDUT_ORIG_CRIADA   2  /* arquivo criado automaticamente (placa explicita) */
#define SDUT_ORIG_AUTO     3  /* detectada via IDPS e carregada do arquivo */
#define SDUT_ORIG_AUTO_NEW 4  /* arquivo criado e placa detectada via IDPS carregada */
#define SDUT_ORIG_AUTO_FB  5  /* placa detectada via IDPS sem dump no arquivo -> fallback COK-001 */
#define SDUT_ORIG_INVALIDA (-1) /* arquivo existente invalido -> fallback COK-001 */

typedef struct {
    int    passo;       /* indice 0..15 */
    int    duty_pct;    /* duty nominal em % (20..100) */
    int    duty_pwm;    /* registrador 0..255 (51..255) */
    double cell_tempD;  /* C: limite de descida CELL */
    double cell_tempU;  /* C: limite de subida CELL */
    double rsx_tempD;   /* C: limite de descida RSX */
    double rsx_tempU;   /* C: limite de subida RSX */
} sdut_passo_t;

typedef struct {
    char         placa[16];          /* tabela carregada (ex.: "COK-001", "SEM-001") */
    char         modelos[32];        /* ex.: "CECHA/B/C/E" */
    char         syscon[16];         /* ex.: "Mullion" ou "Sherwood" */
    char         hw_placa[16];       /* placa detectada via IDPS ("" se indisponivel) */
    int          hw_subcode;         /* Product Sub Code (bytes 6..7 do IDPS: 0x0001..0x000F, 0 = desconhecido) */
    int          n_passos;           /* 3..16 */
    int          origem;             /* SDUT_ORIG_* */
    sdut_passo_t p[SDUT_MAX_PASSOS];
} sdut_tabela_t;

/* Variavel global estatica da tabela SYSCON ativa em RAM */
static sdut_tabela_t DUT_REF_TABLE;

/* ----------------------------------------------------------------------------
 * Linhas padrao embutidas para geracao automatica de SYSCON_DUT_TABLES.txt
 * Contem tabelas oficiais verificadas byte a byte (COK-001 e SEM-001) e os
 * slots comentados das demais familias (prontos para completar sem recompilar).
 * ---------------------------------------------------------------------------- */
static const char * const sdut_linhas_padrao[] = {
    "# SYSCON_DUT_TABLES.txt - Tabelas termicas de referencia por placa-mae PS3 (ps3-DTOOLS Lite)\r\n",
    "# Diretorio esperado: /dev_hdd0/plugins/LOG_TEMP/SYSCON_DUT_TABLES.txt\r\n",
    "# Formato: placa;modelos;syscon;passo;duty_pct;duty_pwm;cell_tempD;cell_tempU;rsx_tempD;rsx_tempU\r\n",
    "# ativa=AUTO detecta a placa pelo IDPS (bytes 6..7); ou fixe manualmente (ex.: ativa=COK-001, ativa=SEM-001).\r\n",
    "# Apagar este arquivo faz o controlador recria-lo automaticamente no proximo boot.\r\n",
    "ativa=AUTO\r\n",
    "\r\n",
    "# --- 1) COK-001 / COK-002 (CECHA, CECHB, CECHC, CECHE) | Mullion 0x7115 | 10 passos ---\r\n",
    "COK-001;CECHA/B/C/E;Mullion;0;20;51;0.0;74.0;0.0;83.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;1;25;64;60.0;75.0;48.0;84.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;2;28;72;61.0;76.0;71.0;85.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;3;30;77;67.0;77.0;77.0;86.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;4;35;90;68.0;78.0;78.0;87.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;5;40;102;71.0;79.0;80.0;88.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;6;45;115;71.5;80.0;80.5;89.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;7;50;128;72.0;81.0;81.0;90.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;8;60;153;72.5;82.0;81.5;91.0\r\n",
    "COK-001;CECHA/B/C/E;Mullion;9;100;255;73.0;85.0;82.0;95.0\r\n",
    "\r\n",
    "# --- 2) SEM-001 (CECHG) | Mullion 0x86D6 | 10 passos ---\r\n",
    "SEM-001;CECHG;Mullion;0;20;51;0.0;76.0;0.0;84.0\r\n",
    "SEM-001;CECHG;Mullion;1;29;74;56.0;77.0;56.0;85.0\r\n",
    "SEM-001;CECHG;Mullion;2;30;77;56.5;82.0;56.5;86.0\r\n",
    "SEM-001;CECHG;Mullion;3;31;80;57.0;83.0;57.0;87.0\r\n",
    "SEM-001;CECHG;Mullion;4;32;82;57.5;84.0;57.5;88.0\r\n",
    "SEM-001;CECHG;Mullion;5;34;87;58.0;85.0;58.0;89.0\r\n",
    "SEM-001;CECHG;Mullion;6;36;92;58.5;86.0;58.5;90.0\r\n",
    "SEM-001;CECHG;Mullion;7;55;141;59.0;87.0;59.0;91.0\r\n",
    "SEM-001;CECHG;Mullion;8;65;166;79.5;88.0;77.0;92.0\r\n",
    "SEM-001;CECHG;Mullion;9;100;255;80.0;91.0;78.0;95.0\r\n",
    "\r\n",
    "# --- 3) DIA-001 / DIA-002 (CECHH, CECHJ, CECHK) | Mullion 0x985B | 16 passos (adicione dump oficial) ---\r\n",
    "# DIA-001;CECHH/J/K;Mullion;0;20;51;0.0;74.0;0.0;83.0\r\n",
    "\r\n",
    "# --- 4) VER-001 (CECHL, CECHP) | Sherwood SW-301 | 16 passos (adicione dump oficial) ---\r\n",
    "# VER-001;CECHL/P;Sherwood;0;20;51;0.0;74.0;0.0;83.0\r\n",
    "\r\n",
    "# --- 5) DYN-001 (CECH-20xx Slim) | Sherwood SW-302 | 16 passos (adicione dump oficial) ---\r\n",
    "# DYN-001;CECH-20xx;Sherwood;0;20;51;0.0;53.0;0.0;60.0\r\n",
    "\r\n",
    "# --- 6) SUR-001 (CECH-21xx Slim) | Sherwood SW2-302 | 16 passos (adicione dump oficial) ---\r\n",
    "# SUR-001;CECH-21xx;Sherwood;0;20;51;0.0;53.0;0.0;60.0\r\n",
    "\r\n",
    "# --- 7) JTP-001 / JSD-001 (CECH-25xx Slim) | Sherwood SW2-303 | 16 passos (adicione dump oficial) ---\r\n",
    "# JTP-001;CECH-25xx;Sherwood;0;20;51;0.0;53.0;0.0;60.0\r\n",
    "\r\n",
    "# --- 8) KTE-001 (CECH-30xx Slim) | Sherwood SW3-301 | 16 passos (adicione dump oficial) ---\r\n",
    "# KTE-001;CECH-30xx;Sherwood;0;20;51;0.0;53.0;0.0;60.0\r\n",
    "\r\n",
    "# --- 9) MSX/MPX/NPX/PQX/PPX/RTX/REX (CECH-40xx..43xx Super Slim) | Sherwood SW3 | 16 passos ---\r\n",
    "# MSX-001;CECH-40xx..43xx;Sherwood;0;20;51;0.0;53.0;0.0;60.0\r\n",
    NULL
};

/* ----------------------------------------------------------------------------
 * Utilitarios locais independentes (sem dependencia externa de fanlite.h)
 * ---------------------------------------------------------------------------- */
static void sdut_copia(char *dst, int cap, const char *src)
{
    int i = 0;
    if (!dst || cap <= 0) return;
    if (src) {
        while (src[i] && i < cap - 1) { dst[i] = src[i]; i++; }
    }
    dst[i] = 0;
}

static char sdut_upper(char c)
{
    return (c >= 'a' && c <= 'z') ? (char)(c - 32) : c;
}

static int sdut_eq_ci(const char *a, const char *b)
{
    int i = 0;
    if (!a || !b) return 0;
    while (a[i] && b[i]) {
        if (sdut_upper(a[i]) != sdut_upper(b[i])) return 0;
        i++;
    }
    return (a[i] == 0 && b[i] == 0) ? 1 : 0;
}

static int sdut_starts_ci(const char *s, const char *pref)
{
    int i = 0;
    if (!s || !pref) return 0;
    while (pref[i]) {
        if (!s[i] || sdut_upper(s[i]) != sdut_upper(pref[i])) return 0;
        i++;
    }
    return 1;
}

static void sdut_trim(char *s)
{
    int i = 0, j = 0, len = 0;
    if (!s) return;
    while (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n') i++;
    while (s[i + len]) len++;
    while (len > 0 && (s[i + len - 1] == ' ' || s[i + len - 1] == '\t' || s[i + len - 1] == '\r' || s[i + len - 1] == '\n')) len--;
    for (j = 0; j < len; ++j) s[j] = s[i + j];
    s[len] = 0;
}

static int sdut_num(const char **pp, double *out)
{
    const char *p = *pp;
    double v = 0.0, f = 0.1;
    int sgn = 1, ok = 0;
    while (*p == ' ' || *p == '\t') p++;
    if (*p == '-') { sgn = -1; p++; } else if (*p == '+') { p++; }
    while (*p >= '0' && *p <= '9') { v = v * 10.0 + (double)(*p - '0'); p++; ok = 1; }
    if (*p == '.' || *p == ',') {
        p++;
        while (*p >= '0' && *p <= '9') { v += (double)(*p - '0') * f; f *= 0.1; p++; ok = 1; }
    }
    if (!ok) return 0;
    *out = v * (double)sgn;
    *pp = p;
    return 1;
}

static int sdut_campo(const char **pp, char *dst, int cap)
{
    const char *p = *pp;
    int n = 0;
    if (!p || !*p) return 0;
    while (*p && *p != ';') {
        if (n < cap - 1) dst[n++] = *p;
        p++;
    }
    dst[n] = 0;
    if (*p == ';') p++;
    *pp = p;
    sdut_trim(dst);
    return (dst[0] != 0) ? 1 : 0;
}

static int sdut_append_str(char *dst, int pos, int cap, const char *s)
{
    int i = 0;
    if (!dst || !s || cap <= 0) return pos;
    while (s[i] && pos < cap - 1) dst[pos++] = s[i++];
    dst[pos] = 0;
    return pos;
}

static int sdut_append_int(char *dst, int pos, int cap, int v)
{
    char tmp[16];
    int n = 0;
    unsigned int u;
    if (v < 0) {
        if (pos < cap - 1) dst[pos++] = '-';
        u = (unsigned int)(-(v + 1)) + 1U;
    } else {
        u = (unsigned int)v;
    }
    if (u == 0U) {
        tmp[n++] = '0';
    } else {
        while (u > 0U && n < 15) { tmp[n++] = (char)('0' + (int)(u % 10U)); u /= 10U; }
    }
    while (n > 0 && pos < cap - 1) dst[pos++] = tmp[--n];
    dst[pos] = 0;
    return pos;
}

static int sdut_append_hex2(char *dst, int pos, int cap, int v)
{
    static const char hex[16] = { '0','1','2','3','4','5','6','7','8','9','A','B','C','D','E','F' };
    if (pos < cap - 1) dst[pos++] = hex[(v >> 4) & 0x0F];
    if (pos < cap - 1) dst[pos++] = hex[v & 0x0F];
    dst[pos] = 0;
    return pos;
}

/* ----------------------------------------------------------------------------
 * Mapeamento de Product Sub Code (IDPS bytes 6..7, big-endian) -> familia de placa PS3
 * ---------------------------------------------------------------------------- */
static const char *sdut_subcode_para_placa(int sub)
{
    switch (sub) {
        case 0x0001: /* CECHA (COK-001) */
        case 0x0002: /* CECHB (COK-001) */
        case 0x0003: /* CECHC (COK-002) */
        case 0x0004: /* CECHE (COK-002) */
            return "COK-001";
        case 0x0005: /* CECHG */
            return "SEM-001";
        case 0x0006: /* CECHH */
        case 0x0007: /* CECHJ / CECHK */
            return "DIA-001";
        case 0x0008: /* CECHL / CECHM / CECHP / CECHQ */
            return "VER-001";
        case 0x0009: /* CECH-20xx */
            return "DYN-001";
        case 0x000A: /* CECH-21xx */
            return "SUR-001";
        case 0x000B: /* CECH-25xx */
            return "JTP-001";
        case 0x000C: /* CECH-30xx */
            return "KTE-001";
        case 0x000D: /* CECH-40xx B/C v1 */
        case 0x000E: /* CECH-40xx A v1 */
        case 0x000F: /* CECH-40xx B/C v2 */
        case 0x0010: /* CECH-40xx A v2 */
        case 0x0011: /* CECH-42xx B/C */
        case 0x0012: /* CECH-42xx A */
        case 0x0013: /* CECH-43xx B/C */
        case 0x0014: /* CECH-43xx A */
            return "MSX-001";
        default:
            return NULL;
    }
}

/* Detecta a placa do console via LV2 syscall 870 (sys_ss_get_console_id).
 * Retorna 1 se identificou com seguranca, 0 caso contrario. */
static int sdut_detecta_placa_hw(char *out_placa, int cap, int *out_subcode)
{
    if (out_placa && cap > 0) out_placa[0] = 0;
    if (out_subcode) *out_subcode = 0;
#ifdef system_call_1
    {
        unsigned char idps[16];
        int i, rc = -1;
        for (i = 0; i < 16; ++i) idps[i] = 0;
        { system_call_1(SDUT_SC_GET_IDPS, (u64)(u32)idps); rc = (int)p1; }
        if (rc == 0 && idps[0] == 0x00 && idps[1] == 0x00 && idps[2] == 0x00 && idps[3] == 0x01) {
            const int sub = (((int)idps[6]) << 8) | (int)idps[7];
            const char *pl = sdut_subcode_para_placa(sub);
            if (out_subcode) *out_subcode = sub;
            if (pl) {
                sdut_copia(out_placa, cap, pl);
                return 1;
            }
        }
    }
#endif
    return 0;
}

/* ----------------------------------------------------------------------------
 * Fallback seguro da COK-001 direto na RAM (usado se arquivo falhar/corromper
 * ou se a placa detectada ainda nao tiver dump oficial no arquivo)
 * ---------------------------------------------------------------------------- */
static void sdut_carrega_cok001_ram(sdut_tabela_t *t)
{
    static const sdut_passo_t cok001[10] = {
        { 0,  20,  51,  0.0, 74.0,  0.0, 83.0 },
        { 1,  25,  64, 60.0, 75.0, 48.0, 84.0 },
        { 2,  28,  72, 61.0, 76.0, 71.0, 85.0 },
        { 3,  30,  77, 67.0, 77.0, 77.0, 86.0 },
        { 4,  35,  90, 68.0, 78.0, 78.0, 87.0 },
        { 5,  40, 102, 71.0, 79.0, 80.0, 88.0 },
        { 6,  45, 115, 71.5, 80.0, 80.5, 89.0 },
        { 7,  50, 128, 72.0, 81.0, 81.0, 90.0 },
        { 8,  60, 153, 72.5, 82.0, 81.5, 91.0 },
        { 9, 100, 255, 73.0, 85.0, 82.0, 95.0 }
    };
    int i;
    sdut_copia(t->placa,   (int)sizeof(t->placa),   "COK-001");
    sdut_copia(t->modelos, (int)sizeof(t->modelos), "CECHA/B/C/E");
    sdut_copia(t->syscon,  (int)sizeof(t->syscon),  "Mullion");
    t->n_passos = 10;
    t->origem   = SDUT_ORIG_FALLBACK;
    for (i = 0; i < 10; ++i) t->p[i] = cok001[i];
}

/* Confere sanidade da tabela lida: >= 3 passos, PWM monotono em MIN_FANSPEED_8BIT..255 (0x33..0xFF) */
static int sdut_valida(const sdut_tabela_t *t)
{
    int i;
    if (!t || t->n_passos < 3 || t->n_passos > SDUT_MAX_PASSOS) return 0;
    for (i = 0; i < t->n_passos; ++i) {
        const sdut_passo_t *p = &t->p[i];
#ifdef MIN_FANSPEED_8BIT
        if (p->duty_pwm < (int)MIN_FANSPEED_8BIT || p->duty_pwm > 255) return 0;
#else
        if (p->duty_pwm < 51 || p->duty_pwm > 255) return 0;
#endif
        if (p->duty_pct < 20 || p->duty_pct > 100) return 0;
        if (p->cell_tempD < 0.0 || p->cell_tempU > 110.0 || p->cell_tempD > p->cell_tempU) return 0;
        if (p->rsx_tempD  < 0.0 || p->rsx_tempU  > 110.0 || p->rsx_tempD  > p->rsx_tempU)  return 0;
        if (i > 0 && p->duty_pwm < t->p[i - 1].duty_pwm) return 0;
    }
    return 1;
}

/* Processa 1 linha do arquivo SYSCON_DUT_TABLES.txt */
static void sdut_parse_linha(const char *linha_raw, const char *hw_placa,
                             char *ativa, int ativa_cap, int *modo_auto, sdut_tabela_t *dst)
{
    char ln[220];
    const char *p;
    char c_placa[16], c_mod[32], c_sys[16], c_tmp[24];
    double v_passo, v_pct, v_pwm, v_cd, v_cu, v_rd, v_ru;
    sdut_passo_t st;

    sdut_copia(ln, (int)sizeof(ln), linha_raw);
    sdut_trim(ln);
    if (!ln[0] || ln[0] == '#') return;

    /* Diretiva ativa=<PLACA|AUTO> */
    if (sdut_starts_ci(ln, "ativa=")) {
        char val[16];
        sdut_copia(val, (int)sizeof(val), ln + 6);
        sdut_trim(val);
        if (!val[0] || sdut_eq_ci(val, SDUT_ATIVA_AUTO)) {
            if (modo_auto) *modo_auto = 1;
            sdut_copia(ativa, ativa_cap, (hw_placa && hw_placa[0]) ? hw_placa : SDUT_PLACA_PAD);
        } else {
            if (modo_auto) *modo_auto = 0;
            sdut_copia(ativa, ativa_cap, val);
        }
        return;
    }

    if (dst->n_passos >= SDUT_MAX_PASSOS) return;

    p = ln;
    if (!sdut_campo(&p, c_placa, (int)sizeof(c_placa))) return;
    if (!sdut_eq_ci(c_placa, ativa)) return; /* ignora outras placas */

    if (!sdut_campo(&p, c_mod, (int)sizeof(c_mod))) return;
    if (!sdut_campo(&p, c_sys, (int)sizeof(c_sys))) return;

    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_passo) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_pct) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_pwm) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_cd) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_cu) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_rd) || *q != 0) return; }
    if (!sdut_campo(&p, c_tmp, (int)sizeof(c_tmp))) return;
    { const char *q = c_tmp; if (!sdut_num(&q, &v_ru) || *q != 0) return; }

    st.passo      = (int)(v_passo + 0.5);
    st.duty_pct   = (int)(v_pct   + 0.5);
    st.duty_pwm   = (int)(v_pwm   + 0.5);
    st.cell_tempD = v_cd;
    st.cell_tempU = v_cu;
    st.rsx_tempD  = v_rd;
    st.rsx_tempU  = v_ru;

    if (dst->n_passos == 0) {
        sdut_copia(dst->placa,   (int)sizeof(dst->placa),   c_placa);
        sdut_copia(dst->modelos, (int)sizeof(dst->modelos), c_mod);
        sdut_copia(dst->syscon,  (int)sizeof(dst->syscon),  c_sys);
    }
    dst->p[dst->n_passos++] = st;
}

/* ----------------------------------------------------------------------------
 * Monta o arquivo SYSCON_DUT_TABLES.txt no diretorio correto (se ausente)
 * Grava linha a linha via cellFsOpen/Write/Close (sem buffer grande na pilha).
 * ---------------------------------------------------------------------------- */
static int sdut_monta_arquivo(const char *caminho)
{
    int fd, k, ok = 1;
    cellFsMkdir(AFL_PLUGINS_DIR, DMODE);
    cellFsMkdir(AFL_SYSCON_DIR,  DMODE);
    if (cellFsOpen(caminho, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_TRUNC, &fd, NULL, 0) != CELL_FS_SUCCEEDED) {
        return 0;
    }
    for (k = 0; sdut_linhas_padrao[k] != NULL; ++k) {
        const char *ln = sdut_linhas_padrao[k];
        u64 len = 0, nw = 0;
        while (ln[len]) len++;
        if (cellFsWrite(fd, ln, len, &nw) != CELL_FS_SUCCEEDED || nw != len) {
            ok = 0;
            break;
        }
    }
    cellFsClose(fd);
    return ok;
}

/* ----------------------------------------------------------------------------
 * Le SYSCON_DUT_TABLES.txt em streaming (blocos de 512 B, zero malloc)
 * ---------------------------------------------------------------------------- */
static int sdut_le_arquivo(const char *caminho, const char *hw_placa, int *out_auto, sdut_tabela_t *dst)
{
    int fd;
    char blk[512], ln[220], ativa[16];
    int lp = 0, skip = 0, modo_auto = 1;
    u64 nr = 0, i;
    sdut_tabela_t tmp;

    if (out_auto) *out_auto = 0;
    if (cellFsOpen(caminho, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;

    _memset(&tmp, sizeof(tmp));
    sdut_copia(ativa, (int)sizeof(ativa), (hw_placa && hw_placa[0]) ? hw_placa : SDUT_PLACA_PAD);

    while ((cellFsRead(fd, blk, sizeof(blk), &nr) == CELL_FS_SUCCEEDED) && nr > 0) {
        for (i = 0; i < nr; ++i) {
            const char c = blk[i];
            if (c == '\n' || c == '\r') {
                if (!skip && lp > 0) {
                    ln[lp] = 0;
                    sdut_parse_linha(ln, hw_placa, ativa, (int)sizeof(ativa), &modo_auto, &tmp);
                }
                lp = 0; skip = 0;
            } else if (lp < (int)sizeof(ln) - 1) {
                ln[lp++] = c;
            } else {
                skip = 1;
            }
        }
    }
    if (!skip && lp > 0) {
        ln[lp] = 0;
        sdut_parse_linha(ln, hw_placa, ativa, (int)sizeof(ativa), &modo_auto, &tmp);
    }
    cellFsClose(fd);

    if (out_auto) *out_auto = modo_auto;
    if (!sdut_valida(&tmp)) return 0;
    *dst = tmp;
    return 1;
}

/* ----------------------------------------------------------------------------
 * Ponto de entrada da camada INICIAL:
 *   - Detecta placa do console via IDPS (bytes 6..7);
 *   - Confere diretorio e arquivo AFL_SYSCON_TBL;
 *   - Se ausente, cria SYSCON_DUT_TABLES.txt com ativa=AUTO;
 *   - Carrega a tabela da placa ativa em DUT_REF_TABLE (com fallback COK-001).
 * ---------------------------------------------------------------------------- */
static int sdut_inicializa(void)
{
    int criou = 0, modo_auto = 0, hw_sub = 0, hw_ok = 0;
    char hw_pl[16];
    int existia = (file_exists(AFL_SYSCON_TBL) && (file_size(AFL_SYSCON_TBL) > 32)) ? 1 : 0;

    hw_pl[0] = 0;
    hw_ok = sdut_detecta_placa_hw(hw_pl, (int)sizeof(hw_pl), &hw_sub);

    cellFsMkdir(AFL_PLUGINS_DIR, DMODE);
    cellFsMkdir(AFL_SYSCON_DIR,  DMODE);

    if (!existia) {
        criou = sdut_monta_arquivo(AFL_SYSCON_TBL);
    }

    if (sdut_le_arquivo(AFL_SYSCON_TBL, hw_ok ? hw_pl : "", &modo_auto, &DUT_REF_TABLE)) {
        sdut_copia(DUT_REF_TABLE.hw_placa, (int)sizeof(DUT_REF_TABLE.hw_placa), hw_pl);
        DUT_REF_TABLE.hw_subcode = hw_sub;
        if (modo_auto && hw_ok) {
            DUT_REF_TABLE.origem = criou ? SDUT_ORIG_AUTO_NEW : SDUT_ORIG_AUTO;
        } else {
            DUT_REF_TABLE.origem = criou ? SDUT_ORIG_CRIADA : SDUT_ORIG_ARQUIVO;
        }
        return DUT_REF_TABLE.origem;
    }

    sdut_carrega_cok001_ram(&DUT_REF_TABLE);
    sdut_copia(DUT_REF_TABLE.hw_placa, (int)sizeof(DUT_REF_TABLE.hw_placa), hw_pl);
    DUT_REF_TABLE.hw_subcode = hw_sub;
    if (modo_auto && hw_ok) {
        DUT_REF_TABLE.origem = SDUT_ORIG_AUTO_FB;
    } else {
        DUT_REF_TABLE.origem = existia ? SDUT_ORIG_INVALIDA : SDUT_ORIG_FALLBACK;
    }
    return DUT_REF_TABLE.origem;
}

/* Formata 1 linha limpa para o cabecalho do LOG_TEMP.txt (sem printf %f / sem snprintf) */
static void sdut_resumo_txt(const sdut_tabela_t *t, char *out, int cap)
{
    const char *orig = "fallback_ram";
    int p_lo = 0, p_hi = 0, pos = 0;
    if (!t || !out || cap <= 0) return;
    out[0] = 0;
    if      (t->origem == SDUT_ORIG_ARQUIVO)  orig = "arquivo";
    else if (t->origem == SDUT_ORIG_CRIADA)   orig = "criada_auto";
    else if (t->origem == SDUT_ORIG_AUTO)     orig = "auto_hw";
    else if (t->origem == SDUT_ORIG_AUTO_NEW) orig = "criada_auto_hw";
    else if (t->origem == SDUT_ORIG_AUTO_FB)  orig = "auto_hw->fallback_COK-001";
    else if (t->origem == SDUT_ORIG_INVALIDA) orig = "invalida->COK-001";
    if (t->n_passos > 0) {
        p_lo = t->p[0].duty_pct;
        p_hi = t->p[t->n_passos - 1].duty_pct;
    }
    pos = sdut_append_str(out, pos, cap, "DUT_REF_TABLE: placa=");
    pos = sdut_append_str(out, pos, cap, t->placa);
    pos = sdut_append_str(out, pos, cap, " (");
    pos = sdut_append_str(out, pos, cap, t->modelos);
    pos = sdut_append_str(out, pos, cap, ", ");
    pos = sdut_append_str(out, pos, cap, t->syscon);
    pos = sdut_append_str(out, pos, cap, ") | passos=");
    pos = sdut_append_int(out, pos, cap, t->n_passos);
    pos = sdut_append_str(out, pos, cap, " | duty=");
    pos = sdut_append_int(out, pos, cap, p_lo);
    pos = sdut_append_str(out, pos, cap, "%-");
    pos = sdut_append_int(out, pos, cap, p_hi);
    pos = sdut_append_str(out, pos, cap, "%");
    if (t->hw_placa[0]) {
        pos = sdut_append_str(out, pos, cap, " | hw=");
        pos = sdut_append_str(out, pos, cap, t->hw_placa);
        pos = sdut_append_str(out, pos, cap, "(0x");
        pos = sdut_append_hex2(out, pos, cap, t->hw_subcode);
        pos = sdut_append_str(out, pos, cap, ")");
    }
    pos = sdut_append_str(out, pos, cap, " | origem=");
    (void)sdut_append_str(out, pos, cap, orig);
}

#endif /* AF_SYSCON_DUT_H */
