/* dfan_prx_mgr.h - Gerenciador PRX LV2 & Gatilho VSH Menu SELECT ~1s (C89, libc-free)
 *
 * Conformidade Sony Cell PSDK 475.001 ("By the Book") & Camada Zero (C0.15-C0.21):
 *   - sys_prx_load_module / start_module / stop_module / unload_module (sys/prx.h)
 *   - sys_memory_get_user_memory_size (sys/memory.h) -> trava VSH Free >= 512 KB
 *   - 6 slots sob demanda (inclui DFAN_MOD_FPS = VshFpsCounter.sprx fora do boot_plugins.txt)
 *   - Gatilho L2+R2 (~150 ms) usando tick monotonico,
 *     EXIGINDO foco VSH somente na XMB (nunca abre em jogo, menu PS in-game ou modo PS2).
 *   - Preserva SELECT+START (popup balao) e L3+R3 no VshFpsCounter (pausado por C0.19).
 *   - Zero heap e zero libc (usa dfan_prx_memzero -> zero import sys_libc na VSH).
 */
#ifndef DFAN_PRX_MGR_H
#define DFAN_PRX_MGR_H

#include <stdint.h>
#include <stddef.h>
#include "dfan_ipc.h"

#if defined(__PPU__) || defined(__CELLOS_LV2__)
#include <sys/prx.h>
#include <sys/prx_error.h>
#include <sys/memory.h>
#else
typedef int32_t sys_prx_id_t;
#ifndef SYS_PRX_RESIDENT
#define SYS_PRX_RESIDENT      0
#endif
#ifndef SYS_PRX_NO_RESIDENT
#define SYS_PRX_NO_RESIDENT   1
#endif
#ifndef SYS_PRX_STOP_OK
#define SYS_PRX_STOP_OK       0
#endif
#ifndef SYS_PRX_STOP_FAILED
#define SYS_PRX_STOP_FAILED   1
#endif
#ifndef CELL_OK
#define CELL_OK               0
#endif
#ifndef CELL_PRX_ERROR_ALREADY_STARTED
#define CELL_PRX_ERROR_ALREADY_STARTED ((int32_t)0x80011133)
#endif
#ifndef CELL_PRX_ERROR_ALREADY_STOPPED
#define CELL_PRX_ERROR_ALREADY_STOPPED ((int32_t)0x80011135)
#endif
#ifndef CELL_PRX_ERROR_CAN_NOT_STOP
#define CELL_PRX_ERROR_CAN_NOT_STOP    ((int32_t)0x80011136)
#endif
#ifndef CELL_PRX_ERROR_LIBRARY_INUSE
#define CELL_PRX_ERROR_LIBRARY_INUSE   ((int32_t)0x8001113e)
#endif
#endif

#define DFAN_PRX_ID_INVALID   ((sys_prx_id_t)-1)

/* Flags de politica por slot */
#define DFAN_SLOT_F_NEEDS_IPC      (1U << 0) /* injeta &api via argp (0 para artemis / VshFpsCounter) */
#define DFAN_SLOT_F_XMB_ONLY       (1U << 1) /* bloqueia carga durante jogo (em_jogo != 0) */
#define DFAN_SLOT_F_NEEDS_SYSCALLS (1U << 2) /* exige syscalls CFW habilitadas (nao [noSC]) */
#define DFAN_SLOT_F_EPHEMERAL      (1U << 3) /* carrega -> executa -> descarrega (wm_mount) */

/* Gatilho VSH Menu: L2+R2 rapido (~150 ms) somente na XMB (bloqueado em jogo/menu PS/PS2) */
#define DFAN_VSH_SELECT_HOLD_US    1000000ULL
#define DFAN_VSH_MENU_HOLD_US      150000ULL
#define DFAN_VSH_MENU_COMBO        (DFAN_PAD_L2 | DFAN_PAD_R2)

/* Mascaras de botoes cellPad (compativeis com pad.h do VSH Menu) */
#define DFAN_PAD_SELECT   (1U << 0)
#define DFAN_PAD_L3       (1U << 1)
#define DFAN_PAD_R3       (1U << 2)
#define DFAN_PAD_START    (1U << 3)
#define DFAN_PAD_UP       (1U << 4)
#define DFAN_PAD_RIGHT    (1U << 5)
#define DFAN_PAD_DOWN     (1U << 6)
#define DFAN_PAD_LEFT     (1U << 7)
#define DFAN_PAD_L2       (1U << 8)
#define DFAN_PAD_R2       (1U << 9)
#define DFAN_PAD_L1       (1U << 10)
#define DFAN_PAD_R1       (1U << 11)
#define DFAN_PAD_TRIANGLE (1U << 12)
#define DFAN_PAD_CIRCLE   (1U << 13)
#define DFAN_PAD_CROSS    (1U << 14)
#define DFAN_PAD_SQUARE   (1U << 15)

typedef struct {
    uint64_t select_press_us;
    uint64_t last_poll_us;
    uint8_t  select_holding;
    uint8_t  menu_triggered_latch;
    uint8_t  prev_select;
    uint8_t  reserved0;
} dfan_vsh_trigger_st_t;

typedef struct {
    uint32_t (*get_vsh_free_kb)(void);
    sys_prx_id_t (*load_module)(const char *path);
    int32_t (*start_module)(sys_prx_id_t id, size_t args, void *argp, int *modres);
    int32_t (*stop_module)(sys_prx_id_t id, int *modres);
    int32_t (*unload_module)(sys_prx_id_t id);
} dfan_prx_ops_t;

typedef struct {
    const char      *name;
    const char      *path;
    uint32_t         policy_flags;
    sys_prx_id_t     prx_id;
    dfan_mod_state_t state;
    int32_t          last_lv2_err;
    uint32_t         load_count;
    uint32_t         unload_count;
    dfan_sat_hooks_t hooks;
    uint8_t          hooks_registered;
    uint8_t          reserved[3];
} dfan_prx_slot_info_t;

typedef struct {
    dfan_prx_slot_info_t     slots[DFAN_MOD_COUNT];
    const dfan_ipc_api_v1_t *host_api;
    dfan_prx_ops_t           ops;
} dfan_prx_mgr_t;

static DFAN_MAYBE_UNUSED void dfan_prx_memzero(void *ptr, size_t n) {
    volatile uint8_t *p = (volatile uint8_t *)ptr;
    while (n--) {
        *p++ = 0U;
    }
}

static DFAN_MAYBE_UNUSED void dfan_vsh_trigger_init(dfan_vsh_trigger_st_t *st) {
    if (!st) return;
    dfan_prx_memzero(st, sizeof(*st));
}

/* Processa estado do controle (tick monotonico em microssegundos).
 * focus_ok: 1 = XMB ou tela do botao PS (In-Game XMB / impose_plugin);
 *           0 = gameplay ativo (abertura BLOQUEADA).
 * Retorna:
 *   1 -> Abrir VSH Menu (L2+R2 segurado >= 150 ms com focus_ok=1 e sem PS2)
 *  -1 -> Fechar VSH Menu (toque em L2+R2 enquanto menu aberto)
 *   0 -> Nenhuma transicao
 */
static DFAN_MAYBE_UNUSED int dfan_vsh_trigger_step(dfan_vsh_trigger_st_t *st,
                                 uint32_t pad_btn,
                                 uint64_t now_us,
                                 int focus_ok,
                                 volatile uint32_t *state_flags) {
    int combo_now, menu_open, edge_press, ps2_mode;

    if (!st || !state_flags) return 0;

    combo_now  = (pad_btn == DFAN_VSH_MENU_COMBO) ? 1 : 0;
    menu_open  = ((*state_flags & DFAN_ST_VSH_MENU_OPEN) != 0U) ? 1 : 0;
    ps2_mode   = ((*state_flags & DFAN_ST_PS2_MODE) != 0U) ? 1 : 0;
    edge_press = (combo_now && !st->prev_select) ? 1 : 0;

    if (menu_open) {
        if (edge_press && !st->menu_triggered_latch) {
            *state_flags &= ~DFAN_ST_VSH_MENU_OPEN;
            st->select_holding = 0U;
            st->menu_triggered_latch = 1U;
            st->prev_select = (uint8_t)combo_now;
            st->last_poll_us = now_us;
            return -1;
        }
        if ((pad_btn & DFAN_VSH_MENU_COMBO) == 0U) {
            st->menu_triggered_latch = 0U;
        }
        st->prev_select = (uint8_t)combo_now;
        st->last_poll_us = now_us;
        return 0;
    }

    /* Menu fechado: bloqueia completamente se sem foco VSH, em jogo (inclui menu PS in-game) ou modo PS2 */
    if (!focus_ok || ps2_mode || ((*state_flags & DFAN_ST_EM_JOGO) != 0U)) {
        st->select_holding = 0U;
        if ((pad_btn & DFAN_VSH_MENU_COMBO) == 0U) st->menu_triggered_latch = 0U;
        st->prev_select = (uint8_t)combo_now;
        st->last_poll_us = now_us;
        return 0;
    }

    /* Exige L2+R2 isolado (sem outros botoes) por >= 150 ms */
    if (combo_now) {
        if (!st->select_holding && !st->menu_triggered_latch) {
            st->select_holding = 1U;
            st->select_press_us = now_us;
        } else if (st->select_holding) {
            if (now_us < st->select_press_us) {
                st->select_press_us = now_us;
            } else if ((now_us - st->select_press_us) >= DFAN_VSH_MENU_HOLD_US) {
                st->select_holding = 0U;
                st->menu_triggered_latch = 1U;
                *state_flags |= DFAN_ST_VSH_MENU_OPEN;
                st->prev_select = (uint8_t)combo_now;
                st->last_poll_us = now_us;
                return 1;
            }
        }
    } else {
        st->select_holding = 0U;
        if ((pad_btn & DFAN_VSH_MENU_COMBO) == 0U) {
            st->menu_triggered_latch = 0U;
        }
    }

    st->prev_select = (uint8_t)combo_now;
    st->last_poll_us = now_us;
    return 0;
}

#if defined(__PPU__) || defined(__CELLOS_LV2__)
static DFAN_MAYBE_UNUSED uint32_t dfan_lv2_get_vsh_free_kb(void) {
    sys_memory_info_t mi;
    mi.total_user_memory = 0;
    mi.available_user_memory = 0;
    if (sys_memory_get_user_memory_size(&mi) != CELL_OK) return 0U;
    return (uint32_t)(mi.available_user_memory / 1024U);
}

static DFAN_MAYBE_UNUSED sys_prx_id_t dfan_lv2_load_module(const char *path) {
    return sys_prx_load_module(path, 0, NULL);
}

static DFAN_MAYBE_UNUSED int32_t dfan_lv2_start_module(sys_prx_id_t id, size_t args, void *argp, int *modres) {
    return (int32_t)sys_prx_start_module(id, args, argp, modres, 0, NULL);
}

static DFAN_MAYBE_UNUSED int32_t dfan_lv2_stop_module(sys_prx_id_t id, int *modres) {
    return (int32_t)sys_prx_stop_module(id, 0, NULL, modres, 0, NULL);
}

static DFAN_MAYBE_UNUSED int32_t dfan_lv2_unload_module(sys_prx_id_t id) {
    return (int32_t)sys_prx_unload_module(id, 0, NULL);
}

static DFAN_MAYBE_UNUSED void dfan_prx_mgr_bind_lv2_ops(dfan_prx_ops_t *ops) {
    ops->get_vsh_free_kb = dfan_lv2_get_vsh_free_kb;
    ops->load_module     = dfan_lv2_load_module;
    ops->start_module    = dfan_lv2_start_module;
    ops->stop_module     = dfan_lv2_stop_module;
    ops->unload_module   = dfan_lv2_unload_module;
}
#endif

static DFAN_MAYBE_UNUSED void dfan_prx_mgr_init(dfan_prx_mgr_t *mgr,
                              const dfan_ipc_api_v1_t *host_api,
                              const dfan_prx_ops_t *ops) {
    static const char *const k_names[DFAN_MOD_COUNT] = {
        "wm_ftp.sprx", "wm_www.sprx", "wm_mount.sprx",
        "artemis.sprx", "wm_mapi.sprx", "VshFpsCounter.sprx"
    };
    static const char *const k_paths[DFAN_MOD_COUNT] = {
        "/dev_hdd0/plugins/wm_ftp.sprx",
        "/dev_hdd0/plugins/wm_www.sprx",
        "/dev_hdd0/plugins/wm_mount.sprx",
        "/dev_hdd0/plugins/artemis.sprx",
        "/dev_hdd0/plugins/wm_mapi.sprx",
        "/dev_hdd0/tmp/wm_res/VshFpsCounter.sprx"
    };
    static const uint32_t k_policy[DFAN_MOD_COUNT] = {
        DFAN_SLOT_F_NEEDS_IPC | DFAN_SLOT_F_XMB_ONLY,                         /* FTP (XMB only, auto-suspend in-game) */
        DFAN_SLOT_F_NEEDS_IPC | DFAN_SLOT_F_XMB_ONLY,                         /* WWW (XMB only, auto-suspend in-game) */
        DFAN_SLOT_F_NEEDS_IPC | DFAN_SLOT_F_XMB_ONLY | DFAN_SLOT_F_NEEDS_SYSCALLS | DFAN_SLOT_F_EPHEMERAL, /* MOUNT */
        DFAN_SLOT_F_NEEDS_IPC | DFAN_SLOT_F_NEEDS_SYSCALLS,                   /* ARTEMIS */
        DFAN_SLOT_F_NEEDS_IPC | DFAN_SLOT_F_NEEDS_SYSCALLS,                   /* MAPI */
        DFAN_SLOT_F_XMB_ONLY                                                  /* VshFpsCounter (XMB sob demanda) */
    };
    int i;

    if (!mgr) return;
    dfan_prx_memzero(mgr, sizeof(*mgr));
    mgr->host_api = host_api;
    if (ops) {
        mgr->ops = *ops;
    }
    for (i = 0; i < (int)DFAN_MOD_COUNT; i++) {
        mgr->slots[i].name         = k_names[i];
        mgr->slots[i].path         = k_paths[i];
        mgr->slots[i].policy_flags = k_policy[i];
        mgr->slots[i].prx_id       = DFAN_PRX_ID_INVALID;
        mgr->slots[i].state        = DFAN_MSTATE_UNLOADED;
    }
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_register_sat(dfan_prx_mgr_t *mgr,
                                     dfan_mod_slot_t slot,
                                     const dfan_sat_hooks_t *hooks) {
    if (!mgr || (unsigned int)slot >= (unsigned int)DFAN_MOD_COUNT || !hooks) return DFAN_ERR_ARG;
    mgr->slots[slot].hooks = *hooks;
    mgr->slots[slot].hooks_registered = 1U;
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_unregister_sat(dfan_prx_mgr_t *mgr, dfan_mod_slot_t slot) {
    if (!mgr || (unsigned int)slot >= (unsigned int)DFAN_MOD_COUNT) return DFAN_ERR_ARG;
    dfan_prx_memzero(&mgr->slots[slot].hooks, sizeof(mgr->slots[slot].hooks));
    mgr->slots[slot].hooks_registered = 0U;
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED dfan_mod_state_t dfan_prx_mgr_query_state(dfan_prx_mgr_t *mgr, dfan_mod_slot_t slot) {
    dfan_prx_slot_info_t *s;
    if (!mgr || (unsigned int)slot >= (unsigned int)DFAN_MOD_COUNT) return DFAN_MSTATE_ERROR;
    s = &mgr->slots[slot];
    if (s->prx_id < 0 || s->state == DFAN_MSTATE_UNLOADED) return DFAN_MSTATE_UNLOADED;
    if (s->hooks_registered) {
        if (s->hooks.is_locked && s->hooks.is_locked()) {
            s->state = DFAN_MSTATE_LOCKED;
            return s->state;
        }
        if (s->hooks.is_busy && s->hooks.is_busy()) {
            s->state = DFAN_MSTATE_BUSY;
            return s->state;
        }
    }
    s->state = DFAN_MSTATE_LOADED;
    return s->state;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_load(dfan_prx_mgr_t *mgr,
                             dfan_mod_slot_t slot,
                             uint32_t state_flags) {
    dfan_prx_slot_info_t *s;
    uint32_t free_kb;
    sys_prx_id_t id;
    int32_t rc;
    int modres = 0;
    const void *api_ptr;

    if (!mgr || (unsigned int)slot >= (unsigned int)DFAN_MOD_COUNT) return DFAN_ERR_ARG;
    if (!mgr->ops.load_module || !mgr->ops.start_module || !mgr->ops.unload_module) return DFAN_ERR_ARG;

    s = &mgr->slots[slot];
    if (s->prx_id >= 0 && s->state != DFAN_MSTATE_UNLOADED) {
        return DFAN_OK;
    }

    if ((s->policy_flags & DFAN_SLOT_F_XMB_ONLY) != 0U &&
        (state_flags & DFAN_ST_EM_JOGO) != 0U) {
        return DFAN_ERR_XMB_ONLY;
    }

    if ((s->policy_flags & DFAN_SLOT_F_NEEDS_SYSCALLS) != 0U &&
        (state_flags & DFAN_ST_SYSCALLS_OFF) != 0U) {
        return DFAN_ERR_NO_SYSCALLS;
    }

    if (mgr->ops.get_vsh_free_kb) {
        free_kb = mgr->ops.get_vsh_free_kb();
        if (free_kb < DFAN_VSH_MIN_FREE_KB) {
            return DFAN_ERR_LOW_MEM;
        }
    }

    id = mgr->ops.load_module(s->path);
    if (id < 0) {
        s->last_lv2_err = (int32_t)id;
        s->state = DFAN_MSTATE_ERROR;
        return DFAN_ERR_ARG;
    }

    if ((s->policy_flags & DFAN_SLOT_F_NEEDS_IPC) != 0U) {
        if (!mgr->host_api) {
            mgr->ops.unload_module(id);
            s->state = DFAN_MSTATE_ERROR;
            return DFAN_ERR_ARG;
        }
        api_ptr = (const void *)mgr->host_api;
        rc = mgr->ops.start_module(id, sizeof(api_ptr), (void *)&api_ptr, &modres);
    } else {
        rc = mgr->ops.start_module(id, 0, NULL, &modres);
    }

    if ((rc != CELL_OK && rc != CELL_PRX_ERROR_ALREADY_STARTED) ||
        (rc == CELL_OK && modres != SYS_PRX_RESIDENT)) {
        s->last_lv2_err = (rc != CELL_OK) ? rc : (int32_t)modres;
        if (rc != CELL_OK) {
            mgr->ops.unload_module(id);
        }
        s->prx_id = DFAN_PRX_ID_INVALID;
        s->hooks_registered = 0U;
        dfan_prx_memzero(&s->hooks, sizeof(s->hooks));
        s->state = (modres == SYS_PRX_NO_RESIDENT && rc == CELL_OK)
                   ? DFAN_MSTATE_UNLOADED : DFAN_MSTATE_ERROR;
        return DFAN_ERR_ARG;
    }

    s->prx_id = id;
    s->last_lv2_err = 0;
    s->state = DFAN_MSTATE_LOADED;
    s->load_count++;
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_unload(dfan_prx_mgr_t *mgr, dfan_mod_slot_t slot) {
    dfan_prx_slot_info_t *s;
    dfan_mod_state_t st;
    int32_t rc_stop, rc_unld;
    int modres = 0;

    if (!mgr || (unsigned int)slot >= (unsigned int)DFAN_MOD_COUNT) return DFAN_ERR_ARG;
    if (!mgr->ops.stop_module || !mgr->ops.unload_module) return DFAN_ERR_ARG;

    s = &mgr->slots[slot];
    if (s->prx_id < 0 || s->state == DFAN_MSTATE_UNLOADED) {
        return DFAN_OK;
    }

    st = dfan_prx_mgr_query_state(mgr, slot);
    if (st == DFAN_MSTATE_BUSY || st == DFAN_MSTATE_LOCKED) {
        return DFAN_ERR_BUSY;
    }

    rc_stop = mgr->ops.stop_module(s->prx_id, &modres);
    if (rc_stop == CELL_PRX_ERROR_CAN_NOT_STOP ||
        rc_stop == CELL_PRX_ERROR_LIBRARY_INUSE ||
        (rc_stop == CELL_OK && modres != SYS_PRX_STOP_OK)) {
        s->last_lv2_err = (rc_stop != CELL_OK) ? rc_stop : (int32_t)modres;
        return DFAN_ERR_BUSY;
    }
    if (rc_stop != CELL_OK && rc_stop != CELL_PRX_ERROR_ALREADY_STOPPED) {
        s->last_lv2_err = rc_stop;
        s->state = DFAN_MSTATE_ERROR;
        return DFAN_ERR_ARG;
    }

    dfan_prx_memzero(&s->hooks, sizeof(s->hooks));
    s->hooks_registered = 0U;

    rc_unld = mgr->ops.unload_module(s->prx_id);
    if (rc_unld != CELL_OK) {
        s->last_lv2_err = rc_unld;
        s->state = DFAN_MSTATE_ERROR;
        return DFAN_ERR_ARG;
    }

    s->prx_id = DFAN_PRX_ID_INVALID;
    s->last_lv2_err = 0;
    s->state = DFAN_MSTATE_UNLOADED;
    s->unload_count++;
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_unload_all(dfan_prx_mgr_t *mgr) {
    int i, still_loaded = 0;
    if (!mgr) return -1;
    for (i = 0; i < (int)DFAN_MOD_COUNT; i++) {
        if (mgr->slots[i].state != DFAN_MSTATE_UNLOADED) {
            if (dfan_prx_mgr_unload(mgr, (dfan_mod_slot_t)i) != DFAN_OK) {
                still_loaded++;
            }
        }
    }
    return still_loaded;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_prepare_disable_syscalls(dfan_prx_mgr_t *mgr) {
    int rc_mapi, rc_art, rc_mnt;
    if (!mgr) return DFAN_ERR_ARG;
    rc_mapi = dfan_prx_mgr_unload(mgr, DFAN_MOD_MAPI);
    rc_art  = dfan_prx_mgr_unload(mgr, DFAN_MOD_ARTEMIS);
    rc_mnt  = dfan_prx_mgr_unload(mgr, DFAN_MOD_MOUNT);
    if (rc_mapi != DFAN_OK) return rc_mapi;
    if (rc_art != DFAN_OK)  return rc_art;
    if (rc_mnt != DFAN_OK)  return rc_mnt;
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED int dfan_prx_mgr_run_ephemeral_mount(dfan_prx_mgr_t *mgr,
                                            uint32_t state_flags,
                                            uint32_t cmd,
                                            const char *arg) {
    int was_loaded, rc_load, rc_task = DFAN_ERR_ARG;
    dfan_prx_slot_info_t *s;

    if (!mgr) return DFAN_ERR_ARG;
    s = &mgr->slots[DFAN_MOD_MOUNT];
    was_loaded = (s->state != DFAN_MSTATE_UNLOADED) ? 1 : 0;

    rc_load = dfan_prx_mgr_load(mgr, DFAN_MOD_MOUNT, state_flags);
    if (rc_load != DFAN_OK) return rc_load;

    if (s->hooks_registered && s->hooks.run_task) {
        rc_task = s->hooks.run_task(cmd, arg);
    }

    if (!was_loaded && dfan_prx_mgr_query_state(mgr, DFAN_MOD_MOUNT) != DFAN_MSTATE_LOCKED) {
        (void)dfan_prx_mgr_unload(mgr, DFAN_MOD_MOUNT);
    }
    return rc_task;
}

#endif /* DFAN_PRX_MGR_H */
