/* ============================================================================
 * dfan_build.h - Manifesto dinamico gerado por scan_engines.py
 * NAO edite nomes de engines aqui: coloque os .h em poll/engines/ e rode
 *   python3 scan_engines.py
 * ============================================================================ */
#ifndef DFAN_BUILD_H
#define DFAN_BUILD_H

#include "dfan_engines_meta.h"

#ifndef AFL_BUILD_SHA
#define AFL_BUILD_SHA "BASE-EMPTY"
#endif

#ifndef DFAN_ENG_COUNT
#define DFAN_ENG_COUNT       0
#endif
#ifndef DFAN_ENG_DEFAULT_IDX
#define DFAN_ENG_DEFAULT_IDX 0
#endif
#ifndef DFAN_HAS_V515
#define DFAN_HAS_V515        0
#endif
#ifndef DFAN_HAS_PURGE
#define DFAN_HAS_PURGE       0
#endif
#ifndef DFAN_HAS_BOOST
#define DFAN_HAS_BOOST       0
#endif
#ifndef DFAN_HAS_P8
#define DFAN_HAS_P8             0
#endif
#ifndef DFAN_P8_COUNT_ENG
#define DFAN_P8_COUNT_ENG       0
#endif
#ifndef DFAN_EMBED_P8_PRESETS_N
#define DFAN_EMBED_P8_PRESETS_N 0
#endif
#ifndef DFAN_EMBED_PRESETS_N
#define DFAN_EMBED_PRESETS_N 0
#endif
#ifndef DFAN_EMBED_PRESETS_SHA
#define DFAN_EMBED_PRESETS_SHA ""
#endif
#ifndef DFAN_HAS_EMBED_CLOCKS
#define DFAN_HAS_EMBED_CLOCKS  0
#endif
#ifndef DFAN_EMBED_CLOCKS_N
#define DFAN_EMBED_CLOCKS_N    0
#endif
#ifndef DFAN_EMBED_CLOCKS_SHA
#define DFAN_EMBED_CLOCKS_SHA  ""
#endif
#ifndef DFAN_HAS_EMBED_VSHFPS
#define DFAN_HAS_EMBED_VSHFPS  0
#endif
#ifndef DFAN_EMBED_VSHFPS_N
#define DFAN_EMBED_VSHFPS_N    0
#endif
#ifndef DFAN_EMBED_VSHFPS_SHA
#define DFAN_EMBED_VSHFPS_SHA  ""
#endif

#ifndef AFL_SOMENTE_KISS
#if DFAN_HAS_V515
#define AFL_SOMENTE_KISS 0
#else
#define AFL_SOMENTE_KISS 1
#endif
#endif

#endif /* DFAN_BUILD_H */
