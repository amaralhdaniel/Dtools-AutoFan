/* ============================================================================
 * dfan_presets_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)
 * ============================================================================ */
#ifndef DFAN_PRESETS_GEN_H
#define DFAN_PRESETS_GEN_H

typedef struct {
    unsigned short xmb_c100;
    unsigned short cell_c100;
    unsigned short rsx_c100;
    unsigned short tol_c100;
    unsigned short boost_c100;
    unsigned short ps2_c100;
    unsigned char  ps2_manual;
    unsigned char  padrao;
    unsigned short purge_jogo_s;
    unsigned short purge_xmb_s;
} dfan_embed_preset_t;

static const dfan_embed_preset_t dfan_embed_presets[DFAN_EMBED_PRESETS_N] = {
    { 6675U, 6975U, 6975U, 200U, 2510U, 0U, 0U, 0U, 120U, 30U }, /* P64+6 */
    { 6875U, 6975U, 6975U, 200U, 2510U, 0U, 0U, 1U, 120U, 30U }, /* P66+4 */
};

typedef struct {
    unsigned char  modo;
    char           engine_nome[16];
    unsigned short xmb_c100;
    unsigned short cell_c100;
    unsigned short rsx_c100;
    unsigned short tol_c100;
    unsigned short boost_c100;
    unsigned char  piso_modo;
    unsigned short piso_c100;
    unsigned char  alvo_var;
    unsigned char  ps2_modo;
    unsigned short ps2_c100;
    unsigned char  kiss_purge;
    unsigned short purge_jogo_s;
    unsigned short purge_xmb_s;
    unsigned char  gravar_logs;
    unsigned short man_c100;
    unsigned short man_ig_c100;
    unsigned char  clock_jogo;
    unsigned short gpu_xmb;
    unsigned short vram_xmb;
    unsigned short gpu_jogo;
    unsigned short vram_jogo;
    char           emerg_nome[16];
    unsigned short emerg_temp_c100;
    unsigned short emerg_desl_c100;
    unsigned char  emerg_teste;
    unsigned char  emerg_atuar;
    unsigned char  emerg_desl_en;
} dfan_embed_defaults_t;

static const dfan_embed_defaults_t dfan_embed_defaults = {
    3U, "FLC", 6875U, 6975U, 6975U, 200U, 2510U, 1U, 2550U, 1U, 0U, 2860U, 1U, 120U, 30U, 1U, 3500U, 0U, 0U, 400U, 500U, 450U, 700U, "PID", 8000U, 8300U, 0U, 1U, 1U
};

typedef struct {
    char          engine[16];
    char          nome[24];
    short         p[8];
    short         bias_c100;
    unsigned char mods;
} dfan_embed_p8_preset_t;

static const dfan_embed_p8_preset_t dfan_embed_p8_presets[DFAN_EMBED_P8_PRESETS_N] = {
    { "PID", "Default", { 400, 28, 18, 220, 100, 25, 75, 5 }, 0, 0x7BU },
    { "PID", "Smooth", { 550, 18, 10, 40, 20, 20, 70, 8 }, 25, 0x57U },
    { "PID", "Classic PI", { 600, 20, 11, 0, 20, 20, 55, 3 }, 25, 0x13U },
    { "PID", "PI No SB", { 600, 20, 11, 0, 20, 20, 55, 3 }, 25, 0x03U },
    { "PID", "Pure P", { 800, 0, 0, 0, 20, 0, 60, 4 }, 25, 0x21U },
    { "PLI", "Default", { 400, 225, 450, 22, 29, 42, 62, 10 }, 0, 0x0FU },
    { "PLI", "Quiet", { 450, 250, 500, 21, 27, 36, 56, 12 }, 0, 0x0FU },
    { "TSM", "Default", { 125, 75, 2, 1, 4, 10, 200, 5 }, -25, 0x1BU },
    { "TSM", "Wide Cruise", { 150, 100, 2, 1, 5, 14, 250, 4 }, -25, 0x1BU },
    { "FLC", "Default", { 250, 300, 120, 40, 45, 12, 75, 20 }, 0, 0x1FU },
    { "FLC", "Firm", { 200, 250, 150, 35, 35, 10, 65, 25 }, 0, 0x1FU },
};

#endif /* DFAN_PRESETS_GEN_H */
