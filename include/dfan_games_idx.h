/* dfan_games_idx.h - Indice binario paginado para Mount Direto no VSH Menu (C89)
 * Lido por dfan_vsh.sprx em paginas de ~2 KB no .bss (zero heap).
 * Gravado atomicamente (.tmp -> rename) por wm_mount.sprx durante Refresh Games XML.
 */
#ifndef DFAN_GAMES_IDX_H
#define DFAN_GAMES_IDX_H

#include <stdint.h>

#define DFAN_IDX_MAGIC        0x44474958U /* "DGIX" */
#define DFAN_IDX_VERSION      1U
#define DFAN_IDX_PATH         "/dev_hdd0/tmp/dfan_games.idx"
#define DFAN_IDX_TMP_PATH     "/dev_hdd0/tmp/dfan_games.idx.tmp"
#define DFAN_IDX_PAGE_ITEMS   12U

/* Tipos de midia */
#define DFAN_MEDIA_PS3_ISO    0U
#define DFAN_MEDIA_PS3_DIR    1U
#define DFAN_MEDIA_PS2_ISO    2U
#define DFAN_MEDIA_PSX_ISO    3U
#define DFAN_MEDIA_PSP_ISO    4U

/* Flags por entrada */
#define DFAN_GFLAG_HDD0       (1U << 0)
#define DFAN_GFLAG_USB_FAT    (1U << 1)
#define DFAN_GFLAG_USB_NTFS   (1U << 2) /* exige rawseciso ativo ate desmontar */
#define DFAN_GFLAG_HAS_PNG    (1U << 3) /* capa PNG 32-bit RGBA resolvida */
#define DFAN_GFLAG_HAS_ICON0  (1U << 4) /* ICON0.PNG em cache /dev_hdd0/tmp/wmtmp */

/* Cabecalho fixo: 32 bytes */
typedef struct {
    uint32_t magic;        /* DFAN_IDX_MAGIC */
    uint16_t version;      /* DFAN_IDX_VERSION */
    uint16_t entry_size;   /* sizeof(dfan_game_entry_t) == 160 */
    uint32_t count;        /* total de registros validos */
    uint32_t crc32;        /* CRC32 dos registros seguintes */
    uint32_t ps3_count;
    uint32_t ps2_count;
    uint32_t psx_count;
    uint32_t psp_count;
} dfan_games_hdr_t;

/* Registro fixo: exatamente 160 bytes (alinhado a 4 bytes, zero padding oculto) */
typedef struct {
    uint8_t  media_type;   /* DFAN_MEDIA_* */
    uint8_t  flags;        /* DFAN_GFLAG_* */
    uint16_t size_mb;      /* tamanho aproximado em MiB (saturado em 65535 = ~64 GiB) */
    char     title_id[12]; /* ex: "BCUS98232\0" */
    char     title[48];    /* nome legivel truncado e terminado em '\0' */
    char     path[96];     /* caminho completo ex: "/dev_hdd0/PS3ISO/..." */
} dfan_game_entry_t;

/* Validacao em tempo de compilacao C89 (tamanho negativo falha o build) */
typedef char dfan_chk_hdr_sz[(sizeof(dfan_games_hdr_t) == 32) ? 1 : -1];
typedef char dfan_chk_ent_sz[(sizeof(dfan_game_entry_t) == 160) ? 1 : -1];

#endif /* DFAN_GAMES_IDX_H */
