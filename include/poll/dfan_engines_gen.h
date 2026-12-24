/* ============================================================================
 * dfan_engines_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)
 * ============================================================================ */
#ifndef DFAN_ENGINES_GEN_H
#define DFAN_ENGINES_GEN_H

#include "engines/pli.h"
#include "engines/tsm.h"
#include "engines/flc.h"
#include "engines/pid.h"

static const dfan_engine_desc_t dfan_engines_tbl[DFAN_ENG_COUNT] = {
    { "PLI", "PLI 4-node relative linear curve w/ 8 params + SB + Purge", (DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND), 185, dfan_pli_passo, 0, 0, &dfan_pli_p8_meta },
    { "TSM", "TSM state machine (ECO/Cruise/Heat/Boost) + SB + Purge", (DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND), 190, dfan_tsm_passo, -25, 1, &dfan_tsm_p8_meta },
    { "FLC", "FLC Takagi-Sugeno incremental 5x5 w/ 8 params + SB + Purge", (DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND), 195, dfan_flc_passo, 0, 2, &dfan_flc_p8_meta },
    { "PID", "Modular PID (P/PI/PD/PID/PI+x3) w/ 8 params + SB + Purge", (DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND), 200, dfan_pid_passo, 0, 3, &dfan_pid_p8_meta },
};

#endif /* DFAN_ENGINES_GEN_H */
