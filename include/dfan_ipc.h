/* dfan_ipc.h - Contrato ABI IPC v1 (C89) entre dfan_vsh.sprx (Host) e Satelites
 *
 * Principios Camada Zero (C0.16 - C0.21):
 *   - Propriedade exclusiva de hardware no Host (fan, SB 0x14, PLL RSX).
 *   - Escritor unico de configuracoes (.cfg AutoFan e VshFpsCounter) no Host sob mutex.
 *   - Injeccao direta de &g_dfan_api via argp de sys_prx_start_module (funciona com [noSC]/HEN).
 *   - Handshake obrigatorio: magic + abi_ver + struct_size (falha -> SYS_PRX_NO_RESIDENT).
 */
#ifndef DFAN_IPC_H
#define DFAN_IPC_H

#include <stdint.h>
#include <stddef.h>

#if defined(__GNUC__) || defined(__SNC__)
#define DFAN_MAYBE_UNUSED __attribute__((unused))
#else
#define DFAN_MAYBE_UNUSED
#endif

#define DFAN_IPC_MAGIC        0x4446414EU /* "DFAN" */
#define DFAN_IPC_ABI_VER      1U
#define DFAN_VSH_MIN_FREE_KB  512U        /* trava de RAM para carga em jogo (C0.18) */

/* Slots de modulos sob demanda gerenciados pelo dfan_vsh.sprx */
typedef enum {
    DFAN_MOD_FTP     = 0, /* /dev_hdd0/plugins/wm_ftp.sprx        */
    DFAN_MOD_WWW     = 1, /* /dev_hdd0/plugins/wm_www.sprx        */
    DFAN_MOD_MOUNT   = 2, /* /dev_hdd0/plugins/wm_mount.sprx      */
    DFAN_MOD_ARTEMIS = 3, /* /dev_hdd0/plugins/artemis.sprx       */
    DFAN_MOD_MAPI    = 4, /* /dev_hdd0/plugins/wm_mapi.sprx       */
    DFAN_MOD_FPS     = 5, /* /dev_hdd0/plugins/VshFpsCounter.sprx */
    DFAN_MOD_COUNT   = 6
} dfan_mod_slot_t;

/* Estado de ciclo de vida de cada modulo */
typedef enum {
    DFAN_MSTATE_UNLOADED = 0,
    DFAN_MSTATE_LOADED   = 1,
    DFAN_MSTATE_BUSY     = 2, /* transferencia FTP / HTTP / Backup em curso */
    DFAN_MSTATE_LOCKED   = 3, /* ex: ISO NTFS rawseciso ativa ate desmontar */
    DFAN_MSTATE_ERROR    = 4
} dfan_mod_state_t;

/* Flags de guarda / estado operacional (bitmask uint32_t) */
#define DFAN_ST_EM_JOGO        (1U << 0)
#define DFAN_ST_PS2_MODE       (1U << 1)
#define DFAN_ST_EMERGENCY      (1U << 2)
#define DFAN_ST_SENSOR_CELL_ER (1U << 3)
#define DFAN_ST_SENSOR_RSX_ER  (1U << 4)
#define DFAN_ST_PURGE_ATIVO    (1U << 5)
#define DFAN_ST_LOGS_REC       (1U << 6)
#define DFAN_ST_OC_AVAIL       (1U << 7)  /* 0 em PS3HEN / sem LV1 */
#define DFAN_ST_SYSCALLS_OFF   (1U << 8)  /* [noSC] ativo */
#define DFAN_ST_VSH_MENU_OPEN  (1U << 9)  /* C0.19: pausa VshFpsCounter (L3+R3 e render) */
#define DFAN_ST_FPS_L3R3_EN       (1U << 10) /* configuracao L3+R3 habilitada */
#define DFAN_ST_CLK_SAFE_FALLBACK (1U << 11) /* failsafe RSX clock: mantem stock 500/650 */
#define DFAN_ST_FTP_BUF_SHIFT     12U        /* bits 12..13: buffer FTP (0=AUTO ate 512K, 1=48K, 2=128K, 3=256K) */
#define DFAN_ST_FTP_BUF_MASK      (3U << DFAN_ST_FTP_BUF_SHIFT)
#define DFAN_ST_PS2_AUTOCFG_EN    (1U << 14) /* Auto .CONFIG PS2 em wm_mount (OFF de fabrica) */
#define DFAN_ST_THERM_SHUTDOWN    (1U << 15) /* >= 83.00 C 5x ticks: corte termico solicitado */

#define DFAN_FTP_BUF_AUTO         0U
#define DFAN_FTP_BUF_48K          1U
#define DFAN_FTP_BUF_128K         2U
#define DFAN_FTP_BUF_256K         3U

/* Snapshot somente leitura de telemetria (copia atomica para wm_www / VshFpsCounter) */
typedef struct {
    int32_t  cell_c100;     /* temperatura CELL em centesimos de C (ex: 6846 = 68.46 C) */
    int32_t  rsx_c100;      /* temperatura RSX em centesimos de C */
    int32_t  sb_c100;       /* Southbridge (0x14) em centesimos de C (0 = indisponivel) */
    int32_t  tgt_xmb_c100;
    int32_t  tgt_cell_c100;
    int32_t  tgt_rsx_c100;
    uint16_t fan_pwm;       /* 0..255 */
    uint16_t gpu_mhz;       /* clock RSX core ao vivo */
    uint16_t vram_mhz;      /* clock RSX VRAM ao vivo */
    uint16_t vsh_free_kb;   /* memoria livre da VSH em KB */
    uint32_t state_flags;   /* bitmask DFAN_ST_* */
    uint16_t guard_rst;
    uint16_t guard_alt;
    uint16_t guard_emg;
    uint16_t reserved0;
    char     mode_char;     /* 'A', 'M', 'S', 'P' */
    char     engine_id[8];  /* "PID", "PLI", "TSM", "FLC" */
    char     preset_id[12]; /* ex: "P66+5" */
    char     title_id[12];  /* ex: "BCUS98232" ou "--" */
    char     hw_short[32];  /* ex: "CECHA00/COK-001" */
    char     syscon_s[32];  /* ex: "Mullion/COK-001" */
    char     build_s[24];   /* ex: "build 2026-12-16-r7" */
} dfan_telemetry_snap_t;

/* Requisicao de ajuste de RSX Clock (validada pelo Gate C0.20 antes de tocar no PLL) */
typedef struct {
    uint16_t xmb_core_mhz;  /* 0 = default, ou >= 300 em passos de 50 MHz */
    uint16_t xmb_vram_mhz;  /* 0 = default, ou >= 400 em passos de 25 MHz */
    uint16_t game_core_mhz; /* 0 = default, ou >= 300 em passos de 50 MHz */
    uint16_t game_vram_mhz; /* 0 = default, ou >= 400 em passos de 25 MHz */
    uint8_t  per_game;      /* 0/1 */
    uint8_t  persist_disk;  /* 0 = RAM Only (Triangulo), 1 = Apply & Save (X) */
    uint16_t reserved0;
} dfan_clock_req_t;

/* Requisicao de ajuste de AutoFan (escrita unica no Host - Gate C0.21) */
typedef struct {
    int32_t  tgt_xmb_c100;
    int32_t  tgt_cell_c100;
    int32_t  tgt_rsx_c100;
    uint8_t  mode_id;       /* 0=AUTO, 1=MANUAL, 2=SYSCON, 3=PS2 */
    uint8_t  engine_idx;    /* 0=PLI, 1=TSM, 2=FLC, 3=PID */
    uint8_t  purge_en;
    uint8_t  logs_en;
    uint8_t  persist_disk;  /* 0 = RAM Only, 1 = Apply & Save */
    uint8_t  fan_min_pct;   /* 0 = manter, ou 20..60 */
    uint8_t  fan_max_pct;   /* 0 = manter, ou 35..100 */
    uint8_t  man_pct;       /* 0 = manter, ou 20..95 */
} dfan_fan_req_t;

/* Callbacks opcionais registrados por um satelite ativo (limpos antes do module_stop) */
typedef struct {
    int  (*is_busy)(void);            /* retorna 1 se FTP/HTTP/Backup estiver em curso */
    int  (*is_locked)(void);          /* retorna 1 se driver (ex: rawseciso NTFS) estiver em uso */
    void (*on_cfg_reload)(void);      /* notificacao de recarga (ex: VshFpsCounter) */
    int  (*run_task)(uint32_t cmd, const char *arg); /* tarefas efemeras de wm_mount */
} dfan_sat_hooks_t;

/* Comandos efemeros para wm_mount.sprx via run_task() */
#define DFAN_MOUNT_CMD_REFRESH_XML   1U
#define DFAN_MOUNT_CMD_MOUNT_ISO     2U
#define DFAN_MOUNT_CMD_BACKUP_DISC   3U
#define DFAN_MOUNT_CMD_UNMOUNT       4U

/* Hand-off assincrono ACT0 (wm_xmb.sprx) -> vsh_ui_thread (dfan_vsh.sprx) */
#define DFAN_XMB_REQ_PATH            "/dev_hdd0/tmp/dfan_xmb_req"
#define DFAN_XMB_REQ_TMP_PATH        "/dev_hdd0/tmp/dfan_xmb_req.tmp"

/* Codigos de erro padronizados da ponte IPC */
#define DFAN_OK                0
#define DFAN_ERR_ARG          -1
#define DFAN_ERR_LOCKED_PS2   -2
#define DFAN_ERR_LOCKED_EMERG -3
#define DFAN_ERR_NO_OC        -4
#define DFAN_ERR_CLOCK_RANGE  -5
#define DFAN_ERR_CLOCK_STEP   -6
#define DFAN_ERR_LOW_MEM      -7
#define DFAN_ERR_BUSY         -8
#define DFAN_ERR_XMB_ONLY     -9
#define DFAN_ERR_NO_SYSCALLS  -10

/* Interface principal injetada pelo Host (dfan_vsh.sprx) nos satelites via argp */
typedef struct {
    uint32_t magic;           /* DFAN_IPC_MAGIC */
    uint16_t abi_ver;         /* DFAN_IPC_ABI_VER */
    uint16_t struct_size;     /* sizeof(dfan_ipc_api_v1_t) */
    const char *build_short;  /* DFAN_BUILD_SHORT */
    const char *web_footer;   /* AFL_UI_RODAPE */

    /* Flag volatil rapida para C0.19 (VshFpsCounter le sem travar mutex) */
    const volatile uint32_t *state_flags_ptr;

    /* Leitura segura de telemetria */
    int (*get_snapshot)(dfan_telemetry_snap_t *out);

    /* Comandos protegidos por mutex no Host (Single-Owner / Single-Writer) */
    int (*apply_fan_cfg)(const dfan_fan_req_t *req);
    int (*apply_rsx_clock)(const dfan_clock_req_t *req);
    int (*set_fps_cfg)(uint32_t fps_flags, int persist_disk);

    /* Registro e limpeza de hooks do satelite (obrigatorio chamar unregister no module_stop) */
    int (*register_sat)(dfan_mod_slot_t slot, const dfan_sat_hooks_t *hooks);
    int (*unregister_sat)(dfan_mod_slot_t slot);
} dfan_ipc_api_v1_t;

/* Validador inline C89 obrigatorio no module_start() de TODO satelite */
static DFAN_MAYBE_UNUSED int dfan_ipc_validate_argp(size_t args, void *argp, const dfan_ipc_api_v1_t **out_api) {
    const dfan_ipc_api_v1_t *api;
    if (!out_api) return DFAN_ERR_ARG;
    *out_api = NULL;
    if (args != sizeof(void *) || !argp) return DFAN_ERR_ARG;
    api = *(const dfan_ipc_api_v1_t *const *)argp;
    if (!api) return DFAN_ERR_ARG;
    if (api->magic != DFAN_IPC_MAGIC) return DFAN_ERR_ARG;
    if (api->abi_ver != DFAN_IPC_ABI_VER) return DFAN_ERR_ARG;
    if (api->struct_size != (uint16_t)sizeof(dfan_ipc_api_v1_t)) return DFAN_ERR_ARG;
    if (!api->get_snapshot || !api->register_sat || !api->unregister_sat) return DFAN_ERR_ARG;
    *out_api = api;
    return DFAN_OK;
}

/* Guarda C0.20 (pura e testavel em PC e PS3): valida requisicao de RSX Clock */
static DFAN_MAYBE_UNUSED int dfan_clock_guard_validate(const dfan_clock_req_t *req,
                                     uint32_t state_flags,
                                     uint16_t live_core_mhz,
                                     uint16_t live_vram_mhz,
                                     int *apply_now,
                                     int *is_overclock) {
    uint16_t eff_core, eff_vram;
    int em_jogo;

    if (!req || !apply_now || !is_overclock) return DFAN_ERR_ARG;
    *apply_now = 0;
    *is_overclock = 0;

    if ((state_flags & DFAN_ST_OC_AVAIL) == 0U) return DFAN_ERR_NO_OC;
    if ((state_flags & DFAN_ST_PS2_MODE) != 0U) return DFAN_ERR_LOCKED_PS2;

    if (req->xmb_core_mhz != 0U) {
        if (req->xmb_core_mhz < 300U || req->xmb_core_mhz > 850U) return DFAN_ERR_CLOCK_RANGE;
        if ((req->xmb_core_mhz % 50U) != 0U) return DFAN_ERR_CLOCK_STEP;
    }
    if (req->game_core_mhz != 0U) {
        if (req->game_core_mhz < 300U || req->game_core_mhz > 850U) return DFAN_ERR_CLOCK_RANGE;
        if ((req->game_core_mhz % 50U) != 0U) return DFAN_ERR_CLOCK_STEP;
    }
    if (req->xmb_vram_mhz != 0U) {
        if (req->xmb_vram_mhz < 400U || req->xmb_vram_mhz > 1000U) return DFAN_ERR_CLOCK_RANGE;
        if ((req->xmb_vram_mhz % 25U) != 0U) return DFAN_ERR_CLOCK_STEP;
    }
    if (req->game_vram_mhz != 0U) {
        if (req->game_vram_mhz < 400U || req->game_vram_mhz > 1000U) return DFAN_ERR_CLOCK_RANGE;
        if ((req->game_vram_mhz % 25U) != 0U) return DFAN_ERR_CLOCK_STEP;
    }

    em_jogo  = ((state_flags & DFAN_ST_EM_JOGO) != 0U) ? 1 : 0;
    eff_core = em_jogo ? req->game_core_mhz : req->xmb_core_mhz;
    eff_vram = em_jogo ? req->game_vram_mhz : req->xmb_vram_mhz;

    if (req->xmb_core_mhz > 500U || req->game_core_mhz > 500U ||
        req->xmb_vram_mhz > 650U || req->game_vram_mhz > 650U) {
        *is_overclock = 1;
    }

    if ((state_flags & DFAN_ST_EMERGENCY) != 0U) {
        if ((eff_core != 0U && eff_core > live_core_mhz) ||
            (eff_vram != 0U && eff_vram > live_vram_mhz)) {
            return DFAN_ERR_LOCKED_EMERG;
        }
    }

    if ((eff_core != 0U && eff_core != live_core_mhz) ||
        (eff_vram != 0U && eff_vram != live_vram_mhz) ||
        (eff_core == 0U && eff_vram == 0U)) {
        *apply_now = 1;
    }
    return DFAN_OK;
}

#endif /* DFAN_IPC_H */
