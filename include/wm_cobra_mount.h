/* wm_cobra_mount.h - Helpers Cobra Mount/Unmount e LV2 FS compartilhados (C89)
 *
 * Compartilhado entre:
 *   - src/wm_mount/wm_mount_main.c (scanner + XML + mount/unmount via IPC, 0 imports)
 *   - src/wm_xmb/wm_xmb_main.c     (micro-proxy ACT0 de idle_plugin, apenas import paf)
 *
 * Conformidade Camada Zero (C0.11, C0.15 - C0.21) & Cell PSDK 475.001:
 *   - ZERO sys_fs, ZERO sys_libc, ZERO sys_net, ZERO malloc/heap, ZERO recursao.
 *   - ZERO sprintf/strcpy/strcat.
 *   - ZERO controle de fan, ZERO RSX clock, ZERO escrita em .cfg.
 *   - Prefixo exclusivo wmc_ (nao colide com simbolos termicos dfan_*).
 */
#ifndef WM_COBRA_MOUNT_H
#define WM_COBRA_MOUNT_H

#include <stdint.h>
#include <stddef.h>
#include "dfan_ipc.h"

#define WMC_MAX_SPLIT          32U

#define WMC_COBRA_SC8                  8
#define WMC_OP_GET_VERSION             0x7000ULL
#define WMC_OP_GET_DISC_TYPE           0x7020ULL
#define WMC_OP_FAKE_STORAGE_EVENT      0x7022ULL
#define WMC_OP_MOUNT_PS3_DISCFILE      0x7024ULL
#define WMC_OP_MOUNT_PSX_DISCFILE      0x7027ULL
#define WMC_OP_MOUNT_PS2_DISCFILE      0x7028ULL
#define WMC_OP_UMOUNT_DISCFILE         0x702CULL
#define WMC_OP_SET_PSP_UMDFILE         0x9003ULL
#define WMC_OP_UNLOAD_VSH_PLUGIN       0x364FULL
#define WMC_OP_MAP_PATHS               0x7964ULL
#define WMC_BDVD_DRIVE                 0x101000000000006ULL

typedef struct {
    uint8_t  reserved;
    uint8_t  adr_control;
    uint8_t  track_number;
    uint8_t  reserved2;
    uint32_t track_start_addr;
} wmc_scsi_track_t;

typedef struct {
    uint64_t size;
    int      is_dir;
} wmc_fs_stat_t;

typedef struct {
    char name[128];
    int  is_dir;
} wmc_fs_dirent_t;

#if defined(__PPU__) || defined(__CELLOS_LV2__)
#include <sys/types.h>
#include <sys/syscall.h>
#include <sys/prx.h>
#include <sys/timer.h>
#include <cell/cell_fs.h>

#define WMC_FS_O_RDONLY  CELL_FS_O_RDONLY
#define WMC_FS_O_WRONLY  CELL_FS_O_WRONLY
#define WMC_FS_O_CREAT   CELL_FS_O_CREAT
#define WMC_FS_O_TRUNC   CELL_FS_O_TRUNC

#else
#include <stdio.h>
#include <sys/stat.h>
#include <dirent.h>
#ifdef _WIN32
#include <direct.h>
#endif

#ifndef SYS_PRX_RESIDENT
#define SYS_PRX_RESIDENT      0
#endif
#ifndef SYS_PRX_NO_RESIDENT
#define SYS_PRX_NO_RESIDENT   1
#endif
#ifndef SYS_PRX_START_OK
#define SYS_PRX_START_OK      0
#endif
#ifndef SYS_PRX_STOP_OK
#define SYS_PRX_STOP_OK       0
#endif
#ifndef SYS_PRX_STOP_FAILED
#define SYS_PRX_STOP_FAILED   1
#endif

#define WMC_FS_O_RDONLY  0
#define WMC_FS_O_WRONLY  1
#define WMC_FS_O_CREAT   0x40
#define WMC_FS_O_TRUNC   0x200

typedef struct {
    uint32_t umount_calls;
    uint32_t psp_clear_calls;
    uint32_t unload_slot0_calls;
    uint32_t unmap_bdvd_calls;
    uint32_t unmap_apphome_calls;
    uint32_t map_bdvd_calls;
    uint32_t map_apphome_calls;
    uint32_t eject_events;
    uint32_t insert_events;
    uint32_t mount_ps3_calls;
    uint32_t mount_ps3_parts;
    uint32_t mount_ps2_calls;
    uint32_t mount_psx_calls;
    uint32_t mount_psp_calls;
    char     last_mounted[128];
    char     last_psp_id[16];
} wmc_sim_log_t;
#endif

/* ============================================================================
 * Estado estatico compartilhado para split ISOs (.bss leve: ~4.2 KB)
 * ============================================================================ */
static char         g_wmc_iso_parts[WMC_MAX_SPLIT][128];
static char        *g_wmc_iso_ptrs[WMC_MAX_SPLIT];
static unsigned int g_wmc_ejected_realdisc = 0U;
#ifndef XMB_PROXY_MODULE
static uint8_t      g_wmc_iso_sec[2048];
static uint8_t      g_wmc_ps2_autocfg_en = 0U; /* OFF de fabrica */

static DFAN_MAYBE_UNUSED void wmc_set_ps2_autocfg_en(uint8_t en) {
    g_wmc_ps2_autocfg_en = en ? 1U : 0U;
}
#endif

/* ============================================================================
 * Helpers C89 puros sem libc (zero sys_libc na VSH)
 * ============================================================================ */
static DFAN_MAYBE_UNUSED void wmc_memzero(void *dst, size_t n) {
    volatile uint8_t *p = (volatile uint8_t *)dst;
    while (n--) *p++ = 0U;
}

static DFAN_MAYBE_UNUSED void wmc_memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--) *d++ = *s++;
}

static DFAN_MAYBE_UNUSED size_t wmc_strlen(const char *s) {
    size_t n = 0;
    if (!s) return 0;
    while (s[n] != '\0') n++;
    return n;
}

static DFAN_MAYBE_UNUSED unsigned char wmc_up(unsigned char c) {
    if (c >= 'a' && c <= 'z') return (unsigned char)(c - ('a' - 'A'));
    return c;
}

static DFAN_MAYBE_UNUSED int wmc_streq(const char *a, const char *b) {
    if (!a || !b) return 0;
    while (*a && *b) {
        if (*a++ != *b++) return 0;
    }
    return (*a == '\0' && *b == '\0') ? 1 : 0;
}

static DFAN_MAYBE_UNUSED int wmc_stricmp(const char *a, const char *b) {
    unsigned char ca, cb;
    if (!a || !b) return 0;
    while (*a && *b) {
        ca = wmc_up((unsigned char)*a++);
        cb = wmc_up((unsigned char)*b++);
        if (ca != cb) return (int)ca - (int)cb;
    }
    return (int)wmc_up((unsigned char)*a) - (int)wmc_up((unsigned char)*b);
}

static DFAN_MAYBE_UNUSED int wmc_starts_with(const char *s, const char *pref) {
    if (!s || !pref) return 0;
    while (*pref) {
        if (*s++ != *pref++) return 0;
    }
    return 1;
}

static DFAN_MAYBE_UNUSED int wmc_stristr(const char *hay, const char *needle) {
    size_t i, j, hl, nl;
    if (!hay || !needle) return 0;
    hl = wmc_strlen(hay);
    nl = wmc_strlen(needle);
    if (nl == 0U || nl > hl) return 0;
    for (i = 0; i + nl <= hl; i++) {
        for (j = 0; j < nl; j++) {
            if (wmc_up((unsigned char)hay[i + j]) != wmc_up((unsigned char)needle[j])) break;
        }
        if (j == nl) return 1;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_ends_with_ci(const char *s, const char *suf) {
    size_t sl, fl, i;
    if (!s || !suf) return 0;
    sl = wmc_strlen(s);
    fl = wmc_strlen(suf);
    if (fl == 0U || sl < fl) return 0;
    for (i = 0; i < fl; i++) {
        if (wmc_up((unsigned char)s[sl - fl + i]) != wmc_up((unsigned char)suf[i])) return 0;
    }
    return 1;
}

static DFAN_MAYBE_UNUSED size_t wmc_str_append(char *dst, size_t cap, size_t pos, const char *src) {
    if (!dst || cap == 0U || !src) return pos;
    while (*src && pos + 1U < cap) dst[pos++] = *src++;
    dst[pos] = '\0';
    return pos;
}

static DFAN_MAYBE_UNUSED size_t wmc_ch_append(char *dst, size_t cap, size_t pos, char ch) {
    if (!dst || cap == 0U) return pos;
    if (pos + 1U < cap) {
        dst[pos++] = ch;
        dst[pos] = '\0';
    }
    return pos;
}

static DFAN_MAYBE_UNUSED size_t wmc_u32_append(char *dst, size_t cap, size_t pos, uint32_t val) {
    char rev[16];
    size_t n = 0;
    if (!dst || cap == 0U) return pos;
    if (val == 0U) {
        rev[n++] = '0';
    } else {
        while (val > 0U && n < sizeof(rev)) {
            rev[n++] = (char)('0' + (val % 10U));
            val /= 10U;
        }
    }
    while (n > 0U && pos + 1U < cap) dst[pos++] = rev[--n];
    dst[pos] = '\0';
    return pos;
}

/* ============================================================================
 * Camada de I/O (LV2 syscalls 801..818 no PS3 | Host VFS em simulacao)
 * ============================================================================ */
#if defined(__PPU__) || defined(__CELLOS_LV2__)

static DFAN_MAYBE_UNUSED int wmc_fs_open(const char *path, int flags, int *fd, uint64_t mode) {
    system_call_6(801, (uint64_t)(uintptr_t)path, (uint64_t)(uint32_t)flags,
                  (uint64_t)(uintptr_t)fd, mode, 0ULL, 0ULL);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_read(int fd, void *buf, uint64_t nbytes, uint64_t *nread) {
    system_call_4(802, (uint64_t)(uint32_t)fd, (uint64_t)(uintptr_t)buf,
                  nbytes, (uint64_t)(uintptr_t)nread);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_write(int fd, const void *buf, uint64_t nbytes, uint64_t *nwrite) {
    system_call_4(803, (uint64_t)(uint32_t)fd, (uint64_t)(uintptr_t)buf,
                  nbytes, (uint64_t)(uintptr_t)nwrite);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_close(int fd) {
    system_call_1(804, (uint64_t)(uint32_t)fd);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_opendir(const char *path, int *fd) {
    system_call_2(805, (uint64_t)(uintptr_t)path, (uint64_t)(uintptr_t)fd);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_lv2_sc_readdir(int fd, CellFsDirent *ent, uint64_t *nread) {
    system_call_3(806, (uint64_t)(uint32_t)fd, (uint64_t)(uintptr_t)ent,
                  (uint64_t)(uintptr_t)nread);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_readdir(int fd, wmc_fs_dirent_t *out) {
    CellFsDirent ent;
    uint64_t nread = 0;
    wmc_memzero(&ent, sizeof(ent));
    if (wmc_lv2_sc_readdir(fd, &ent, &nread) != 0 || nread == 0ULL) return 0;
    out->name[0] = '\0';
    (void)wmc_str_append(out->name, sizeof(out->name), 0, ent.d_name);
    out->is_dir = (ent.d_type == CELL_FS_TYPE_DIRECTORY) ? 1 : 0;
    return 1;
}

static DFAN_MAYBE_UNUSED int wmc_fs_closedir(int fd) {
    system_call_1(807, (uint64_t)(uint32_t)fd);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_lv2_sc_stat(const char *path, CellFsStat *cs) {
    system_call_2(808, (uint64_t)(uintptr_t)path, (uint64_t)(uintptr_t)cs);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_stat(const char *path, wmc_fs_stat_t *st) {
    CellFsStat cs;
    wmc_memzero(&cs, sizeof(cs));
    if (wmc_lv2_sc_stat(path, &cs) != 0) return -1;
    if (st) {
        st->size   = cs.st_size;
        st->is_dir = ((cs.st_mode & CELL_FS_S_IFDIR) != 0U) ? 1 : 0;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_mkdir(const char *path) {
    system_call_2(811, (uint64_t)(uintptr_t)path, 0777ULL);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_rename(const char *from, const char *to) {
    system_call_2(812, (uint64_t)(uintptr_t)from, (uint64_t)(uintptr_t)to);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_unlink(const char *path) {
    system_call_1(814, (uint64_t)(uintptr_t)path);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_fs_lseek(int fd, int64_t off, uint64_t *pos) {
    uint64_t dummy = 0;
    uint64_t *p = pos ? pos : &dummy;
    system_call_4(818, (uint64_t)(uint32_t)fd, (uint64_t)off, 0ULL, (uint64_t)(uintptr_t)p);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_sc_cobra_ver(uint32_t *ver) {
    system_call_2(WMC_COBRA_SC8, WMC_OP_GET_VERSION, (uint64_t)(uintptr_t)ver);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_available(void) {
    uint32_t ver = 0x99999999U;
    return (wmc_sc_cobra_ver(&ver) >= 0 && ver != 0x99999999U && ver != 0U) ? 1 : 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_get_disc_type(unsigned int *r, unsigned int *e, unsigned int *f) {
    system_call_4(WMC_COBRA_SC8, WMC_OP_GET_DISC_TYPE,
                  (uint64_t)(uintptr_t)r, (uint64_t)(uintptr_t)e, (uint64_t)(uintptr_t)f);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_fake_event(uint64_t ev, uint64_t param, uint64_t dev) {
    system_call_4(WMC_COBRA_SC8, WMC_OP_FAKE_STORAGE_EVENT, ev, param, dev);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_umount_discfile(void) {
    system_call_1(WMC_COBRA_SC8, WMC_OP_UMOUNT_DISCFILE);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_set_psp_umd(const char *file, const char *id, int prom) {
    system_call_4(WMC_COBRA_SC8, WMC_OP_SET_PSP_UMDFILE,
                  (uint64_t)(uintptr_t)file, (uint64_t)(uintptr_t)id, (uint64_t)(uint32_t)prom);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_unload_vsh_plugin(uint32_t slot) {
    system_call_2(WMC_COBRA_SC8, WMC_OP_UNLOAD_VSH_PLUGIN, (uint64_t)slot);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_map_path(const char *oldp, const char *newp) {
    char *old_a[1];
    char *new_a[1];
    old_a[0] = (char *)(uintptr_t)oldp;
    new_a[0] = (char *)(uintptr_t)newp;
    system_call_4(WMC_COBRA_SC8, WMC_OP_MAP_PATHS,
                  (uint64_t)(uintptr_t)old_a, (uint64_t)(uintptr_t)new_a, 1ULL);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_ps3(unsigned int cnt, char **files) {
    system_call_3(WMC_COBRA_SC8, WMC_OP_MOUNT_PS3_DISCFILE,
                  (uint64_t)cnt, (uint64_t)(uintptr_t)files);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_ps2(unsigned int cnt, char **files, unsigned int ntr, wmc_scsi_track_t *tr) {
    system_call_5(WMC_COBRA_SC8, WMC_OP_MOUNT_PS2_DISCFILE,
                  (uint64_t)cnt, (uint64_t)(uintptr_t)files,
                  (uint64_t)ntr, (uint64_t)(uintptr_t)tr);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_psx(char *file, unsigned int ntr, wmc_scsi_track_t *tr) {
    system_call_4(WMC_COBRA_SC8, WMC_OP_MOUNT_PSX_DISCFILE,
                  (uint64_t)(uintptr_t)file, (uint64_t)ntr, (uint64_t)(uintptr_t)tr);
    return_to_user_prog(int);
}

static DFAN_MAYBE_UNUSED void wmc_sleep_us(uint32_t us) {
    (void)sys_timer_usleep(us);
}

#else /* Host Simulation */

static char          g_wmc_sim_root[256] = "";
static FILE         *g_wmc_sim_files[16];
static DIR          *g_wmc_sim_dirs[8];
static wmc_sim_log_t g_wmc_sim_log;
static int           g_wmc_sim_cobra_avail = 1;

static DFAN_MAYBE_UNUSED void wmc_sim_set_root(const char *root_dir) {
    wmc_memzero(g_wmc_sim_root, sizeof(g_wmc_sim_root));
    if (root_dir) (void)wmc_str_append(g_wmc_sim_root, sizeof(g_wmc_sim_root), 0, root_dir);
}

static DFAN_MAYBE_UNUSED void wmc_sim_reset_log(void) {
    wmc_memzero(&g_wmc_sim_log, sizeof(g_wmc_sim_log));
}

static DFAN_MAYBE_UNUSED void wmc_sim_get_log(wmc_sim_log_t *out) {
    if (out) wmc_memcpy(out, &g_wmc_sim_log, sizeof(*out));
}

static DFAN_MAYBE_UNUSED void wmc_sim_set_cobra(int avail) {
    g_wmc_sim_cobra_avail = avail ? 1 : 0;
}

static DFAN_MAYBE_UNUSED void wmc_sim_host_path(char *dst, size_t cap, const char *ps3_path) {
    size_t p = 0;
    dst[0] = '\0';
    p = wmc_str_append(dst, cap, p, g_wmc_sim_root);
    (void)wmc_str_append(dst, cap, p, ps3_path);
}

static DFAN_MAYBE_UNUSED int wmc_fs_open(const char *path, int flags, int *fd, uint64_t mode) {
    char hp[384];
    int i;
    const char *fm = ((flags & WMC_FS_O_WRONLY) != 0) ? "wb" : "rb";
    (void)mode;
    if (!fd) return -1;
    wmc_sim_host_path(hp, sizeof(hp), path);
    for (i = 0; i < 16; i++) {
        if (!g_wmc_sim_files[i]) {
            g_wmc_sim_files[i] = fopen(hp, fm);
            if (!g_wmc_sim_files[i]) return -1;
            *fd = i;
            return 0;
        }
    }
    return -1;
}

static DFAN_MAYBE_UNUSED int wmc_fs_read(int fd, void *buf, uint64_t nbytes, uint64_t *nread) {
    size_t r;
    if (fd < 0 || fd >= 16 || !g_wmc_sim_files[fd]) return -1;
    r = fread(buf, 1, (size_t)nbytes, g_wmc_sim_files[fd]);
    if (nread) *nread = (uint64_t)r;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_write(int fd, const void *buf, uint64_t nbytes, uint64_t *nwrite) {
    size_t w;
    if (fd < 0 || fd >= 16 || !g_wmc_sim_files[fd]) return -1;
    w = fwrite(buf, 1, (size_t)nbytes, g_wmc_sim_files[fd]);
    if (nwrite) *nwrite = (uint64_t)w;
    return (w == (size_t)nbytes) ? 0 : -1;
}

static DFAN_MAYBE_UNUSED int wmc_fs_close(int fd) {
    if (fd < 0 || fd >= 16 || !g_wmc_sim_files[fd]) return -1;
    (void)fclose(g_wmc_sim_files[fd]);
    g_wmc_sim_files[fd] = NULL;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_opendir(const char *path, int *fd) {
    char hp[384];
    int i;
    if (!fd) return -1;
    wmc_sim_host_path(hp, sizeof(hp), path);
    for (i = 0; i < 8; i++) {
        if (!g_wmc_sim_dirs[i]) {
            g_wmc_sim_dirs[i] = opendir(hp);
            if (!g_wmc_sim_dirs[i]) return -1;
            *fd = i;
            return 0;
        }
    }
    return -1;
}

static DFAN_MAYBE_UNUSED int wmc_fs_readdir(int fd, wmc_fs_dirent_t *out) {
    struct dirent *de;
    if (fd < 0 || fd >= 8 || !g_wmc_sim_dirs[fd] || !out) return 0;
    de = readdir(g_wmc_sim_dirs[fd]);
    if (!de) return 0;
    out->name[0] = '\0';
    (void)wmc_str_append(out->name, sizeof(out->name), 0, de->d_name);
    out->is_dir = 0;
    return 1;
}

static DFAN_MAYBE_UNUSED int wmc_fs_closedir(int fd) {
    if (fd < 0 || fd >= 8 || !g_wmc_sim_dirs[fd]) return -1;
    (void)closedir(g_wmc_sim_dirs[fd]);
    g_wmc_sim_dirs[fd] = NULL;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_stat(const char *path, wmc_fs_stat_t *st) {
    char hp[384];
    struct stat sb;
    wmc_sim_host_path(hp, sizeof(hp), path);
    if (stat(hp, &sb) != 0) return -1;
    if (st) {
        st->size   = (uint64_t)sb.st_size;
        st->is_dir = S_ISDIR(sb.st_mode) ? 1 : 0;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_mkdir(const char *path) {
    char hp[384];
    wmc_sim_host_path(hp, sizeof(hp), path);
#ifdef _WIN32
    return _mkdir(hp);
#else
    return mkdir(hp, 0777);
#endif
}

static DFAN_MAYBE_UNUSED int wmc_fs_rename(const char *from, const char *to) {
    char hf[384], ht[384];
    wmc_sim_host_path(hf, sizeof(hf), from);
    wmc_sim_host_path(ht, sizeof(ht), to);
    (void)remove(ht);
    return rename(hf, ht);
}

static DFAN_MAYBE_UNUSED int wmc_fs_unlink(const char *path) {
    char hp[384];
    wmc_sim_host_path(hp, sizeof(hp), path);
    return remove(hp);
}

static DFAN_MAYBE_UNUSED int wmc_fs_lseek(int fd, int64_t off, uint64_t *pos) {
    if (fd < 0 || fd >= 16 || !g_wmc_sim_files[fd]) return -1;
    if (fseek(g_wmc_sim_files[fd], (long)off, SEEK_SET) != 0) return -1;
    if (pos) *pos = (uint64_t)off;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_available(void) {
    return g_wmc_sim_cobra_avail ? 1 : 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_get_disc_type(unsigned int *r, unsigned int *e, unsigned int *f) {
    if (r) *r = 0U;
    if (e) *e = 0xFF71U;
    if (f) *f = 0xFF71U;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_fake_event(uint64_t ev, uint64_t param, uint64_t dev) {
    (void)param; (void)dev;
    if (ev == 8ULL) g_wmc_sim_log.eject_events++;
    if (ev == 3ULL) g_wmc_sim_log.insert_events++;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_umount_discfile(void) {
    g_wmc_sim_log.umount_calls++;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_set_psp_umd(const char *file, const char *id, int prom) {
    (void)prom;
    if (!file || file[0] == '\0') {
        g_wmc_sim_log.psp_clear_calls++;
    } else {
        g_wmc_sim_log.mount_psp_calls++;
        (void)wmc_str_append(g_wmc_sim_log.last_mounted, sizeof(g_wmc_sim_log.last_mounted), 0, file);
        (void)wmc_str_append(g_wmc_sim_log.last_psp_id, sizeof(g_wmc_sim_log.last_psp_id), 0, id ? id : "");
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_unload_vsh_plugin(uint32_t slot) {
    if (slot == 0U) g_wmc_sim_log.unload_slot0_calls++;
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_map_path(const char *oldp, const char *newp) {
    if (wmc_streq(oldp, "/dev_bdvd")) {
        if (!newp) g_wmc_sim_log.unmap_bdvd_calls++;
        else {
            g_wmc_sim_log.map_bdvd_calls++;
            (void)wmc_str_append(g_wmc_sim_log.last_mounted, sizeof(g_wmc_sim_log.last_mounted), 0, newp);
        }
    } else if (wmc_streq(oldp, "/app_home")) {
        if (!newp) g_wmc_sim_log.unmap_apphome_calls++;
        else       g_wmc_sim_log.map_apphome_calls++;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_ps3(unsigned int cnt, char **files) {
    g_wmc_sim_log.mount_ps3_calls++;
    g_wmc_sim_log.mount_ps3_parts = cnt;
    if (cnt > 0U && files && files[0]) {
        (void)wmc_str_append(g_wmc_sim_log.last_mounted, sizeof(g_wmc_sim_log.last_mounted), 0, files[0]);
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_ps2(unsigned int cnt, char **files, unsigned int ntr, wmc_scsi_track_t *tr) {
    (void)ntr; (void)tr;
    g_wmc_sim_log.mount_ps2_calls++;
    if (cnt > 0U && files && files[0]) {
        (void)wmc_str_append(g_wmc_sim_log.last_mounted, sizeof(g_wmc_sim_log.last_mounted), 0, files[0]);
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_cobra_mount_psx(char *file, unsigned int ntr, wmc_scsi_track_t *tr) {
    (void)ntr; (void)tr;
    g_wmc_sim_log.mount_psx_calls++;
    if (file) {
        (void)wmc_str_append(g_wmc_sim_log.last_mounted, sizeof(g_wmc_sim_log.last_mounted), 0, file);
    }
    return 0;
}

static DFAN_MAYBE_UNUSED void wmc_sleep_us(uint32_t us) { (void)us; }
#endif

static DFAN_MAYBE_UNUSED int wmc_fs_exists(const char *path) {
    wmc_fs_stat_t st;
    return (wmc_fs_stat(path, &st) == 0) ? 1 : 0;
}

static DFAN_MAYBE_UNUSED int wmc_fs_is_dir(const char *path) {
    wmc_fs_stat_t st;
    if (wmc_fs_stat(path, &st) != 0) return 0;
    return st.is_dir;
}

/* ============================================================================
 * Comandos Cobra UNMOUNT e MOUNT (PS3 ISO/split, PS3 JB, PS2, PS1, PSP)
 * ============================================================================ */
static DFAN_MAYBE_UNUSED void wmc_send_fake_eject(void) {
    (void)wmc_cobra_get_disc_type(&g_wmc_ejected_realdisc, NULL, NULL);
    (void)wmc_cobra_fake_event(4ULL, 0ULL, WMC_BDVD_DRIVE);
    (void)wmc_cobra_fake_event(8ULL, 0ULL, WMC_BDVD_DRIVE);
}

static DFAN_MAYBE_UNUSED void wmc_send_fake_insert(void) {
    uint64_t param = ((uint64_t)g_wmc_ejected_realdisc) << 32;
    (void)wmc_cobra_get_disc_type(&g_wmc_ejected_realdisc, NULL, NULL);
    (void)wmc_cobra_fake_event(7ULL, 0ULL, WMC_BDVD_DRIVE);
    (void)wmc_cobra_fake_event(3ULL, param, WMC_BDVD_DRIVE);
}

static DFAN_MAYBE_UNUSED int wmc_cmd_unmount_internal(int reinsert_real_disc) {
    unsigned int real_dt = 0U, eff_dt = 0U, fake_dt = 0U;

    (void)wmc_cobra_get_disc_type(&real_dt, &eff_dt, &fake_dt);
    if (eff_dt != 0U) {
        wmc_send_fake_eject();
        wmc_sleep_us(20000U);
    }

    (void)wmc_cobra_umount_discfile();
    (void)wmc_cobra_set_psp_umd(NULL, NULL, 0);
    (void)wmc_cobra_unload_vsh_plugin(0U);
    (void)wmc_cobra_map_path("/dev_bdvd", NULL);
    (void)wmc_cobra_map_path("//dev_bdvd", NULL);
    (void)wmc_cobra_map_path("/app_home", NULL);
    (void)wmc_cobra_map_path("/app_home/PS3_GAME", NULL);

    wmc_sleep_us(4000U);
    wmc_send_fake_eject();
    wmc_sleep_us(4000U);

    if (reinsert_real_disc && real_dt != 0U) {
        wmc_send_fake_insert();
    }
    return DFAN_OK;
}

static DFAN_MAYBE_UNUSED unsigned int wmc_collect_split_parts(const char *path0) {
    unsigned int cnt = 1U;
    size_t len = wmc_strlen(path0);

    (void)wmc_str_append(g_wmc_iso_parts[0], sizeof(g_wmc_iso_parts[0]), 0, path0);
    g_wmc_iso_ptrs[0] = g_wmc_iso_parts[0];

    if (wmc_ends_with_ci(path0, ".iso.0") && len > 2U && len + 4U < sizeof(g_wmc_iso_parts[0])) {
        char base[128];
        size_t blen = len - 2U;
        size_t i;
        for (i = 0U; i < blen && i + 1U < sizeof(base); i++) base[i] = path0[i];
        base[i] = '\0';

        for (cnt = 1U; cnt < WMC_MAX_SPLIT; cnt++) {
            size_t p = wmc_str_append(g_wmc_iso_parts[cnt], sizeof(g_wmc_iso_parts[cnt]), 0, base);
            p = wmc_ch_append(g_wmc_iso_parts[cnt], sizeof(g_wmc_iso_parts[cnt]), p, '.');
            (void)wmc_u32_append(g_wmc_iso_parts[cnt], sizeof(g_wmc_iso_parts[cnt]), p, (uint32_t)cnt);
            if (!wmc_fs_exists(g_wmc_iso_parts[cnt])) break;
            g_wmc_iso_ptrs[cnt] = g_wmc_iso_parts[cnt];
        }
    }
    return cnt;
}

#ifndef XMB_PROXY_MODULE
/* ============================================================================
 * Auto .CONFIG para PS2 ISO (busca em /dev_hdd0/game/PS2CONFIG/, nunca sobrescreve)
 * ============================================================================ */
static DFAN_MAYBE_UNUSED int wmc_is_digit(unsigned char c) {
    return (c >= '0' && c <= '9') ? 1 : 0;
}

static DFAN_MAYBE_UNUSED int wmc_is_upper(unsigned char c) {
    return (c >= 'A' && c <= 'Z') ? 1 : 0;
}

static DFAN_MAYBE_UNUSED uint32_t wmc_iso_le32(const uint8_t *p) {
    return (uint32_t)p[0] |
           ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) |
           ((uint32_t)p[3] << 24);
}

/* Normaliza SLUS_208.11 ou SLUS-20811 -> "SLUS_208.11" */
static DFAN_MAYBE_UNUSED int wmc_match_ps2_id_at(const char *s, size_t max_len,
                                                 int require_end_delim, char out[12]) {
    unsigned char c0, c1, c2, c3;
    if (!s || max_len < 10U) return 0;
    c0 = wmc_up((unsigned char)s[0]);
    c1 = wmc_up((unsigned char)s[1]);
    c2 = wmc_up((unsigned char)s[2]);
    c3 = wmc_up((unsigned char)s[3]);
    if (c0 != 'S' || (c1 != 'L' && c1 != 'C')) return 0;
    if (!wmc_is_upper(c2) || !wmc_is_upper(c3)) return 0;

    if (max_len >= 11U && s[4] == '_' &&
        wmc_is_digit((unsigned char)s[5]) &&
        wmc_is_digit((unsigned char)s[6]) &&
        wmc_is_digit((unsigned char)s[7]) &&
        s[8] == '.' &&
        wmc_is_digit((unsigned char)s[9]) &&
        wmc_is_digit((unsigned char)s[10])) {
        if (require_end_delim && max_len > 11U && s[11] != '\0' && s[11] != ';') return 0;
        if (!require_end_delim && max_len > 11U && wmc_is_digit((unsigned char)s[11])) return 0;
        out[0] = (char)c0; out[1] = (char)c1; out[2] = (char)c2; out[3] = (char)c3;
        out[4] = '_';
        out[5] = s[5]; out[6] = s[6]; out[7] = s[7];
        out[8] = '.';
        out[9] = s[9]; out[10] = s[10];
        out[11] = '\0';
        return 1;
    }

    if (!require_end_delim && s[4] == '-' &&
        wmc_is_digit((unsigned char)s[5]) &&
        wmc_is_digit((unsigned char)s[6]) &&
        wmc_is_digit((unsigned char)s[7]) &&
        wmc_is_digit((unsigned char)s[8]) &&
        wmc_is_digit((unsigned char)s[9])) {
        if (max_len > 10U && wmc_is_digit((unsigned char)s[10])) return 0;
        out[0] = (char)c0; out[1] = (char)c1; out[2] = (char)c2; out[3] = (char)c3;
        out[4] = '_';
        out[5] = s[5]; out[6] = s[6]; out[7] = s[7];
        out[8] = '.';
        out[9] = s[8]; out[10] = s[9];
        out[11] = '\0';
        return 1;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_ps2_id_from_name(const char *path, char out[12]) {
    const char *base = path;
    size_t len, i;
    if (!path) return 0;
    while (*path) {
        if (*path == '/') base = path + 1;
        path++;
    }
    len = wmc_strlen(base);
    for (i = 0U; i + 10U <= len; i++) {
        if (wmc_match_ps2_id_at(base + i, len - i, 0, out)) return 1;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED int wmc_ps2_id_from_iso(const char *iso_path, char out[12]) {
    int fd = -1, found = 0;
    uint64_t nrd = 0ULL;
    uint32_t root_lba = 0U, root_sz = 0U, sec_cnt, s;

    if (!iso_path || wmc_fs_open(iso_path, WMC_FS_O_RDONLY, &fd, 0U) != 0 || fd < 0) {
        return 0;
    }
    if (wmc_fs_lseek(fd, (int64_t)(16U * 2048U), NULL) != 0 ||
        wmc_fs_read(fd, g_wmc_iso_sec, 2048ULL, &nrd) != 0 || nrd != 2048ULL) {
        (void)wmc_fs_close(fd);
        return 0;
    }
    if (g_wmc_iso_sec[0] != 1U ||
        g_wmc_iso_sec[1] != 'C' || g_wmc_iso_sec[2] != 'D' ||
        g_wmc_iso_sec[3] != '0' || g_wmc_iso_sec[4] != '0' ||
        g_wmc_iso_sec[5] != '1') {
        (void)wmc_fs_close(fd);
        return 0;
    }

    root_lba = wmc_iso_le32(g_wmc_iso_sec + 156U + 2U);
    root_sz  = wmc_iso_le32(g_wmc_iso_sec + 156U + 10U);
    if (root_lba < 17U || root_sz == 0U) {
        (void)wmc_fs_close(fd);
        return 0;
    }

    sec_cnt = (root_sz + 2047U) / 2048U;
    if (sec_cnt > 16U) sec_cnt = 16U;

    for (s = 0U; s < sec_cnt && !found; s++) {
        size_t pos = 0U;
        if (wmc_fs_lseek(fd, (int64_t)((uint64_t)(root_lba + s) * 2048ULL), NULL) != 0 ||
            wmc_fs_read(fd, g_wmc_iso_sec, 2048ULL, &nrd) != 0 || nrd != 2048ULL) {
            break;
        }
        while (pos < 2048U) {
            uint8_t rlen = g_wmc_iso_sec[pos];
            uint8_t flags, nlen;
            if (rlen == 0U) break;
            if (pos + (size_t)rlen > 2048U || rlen < 34U) break;
            flags = g_wmc_iso_sec[pos + 25U];
            nlen  = g_wmc_iso_sec[pos + 32U];
            if ((flags & 0x02U) == 0U && nlen >= 11U && nlen <= 20U &&
                pos + 33U + (size_t)nlen <= pos + (size_t)rlen) {
                char ent[24];
                size_t k;
                for (k = 0U; k < (size_t)nlen; k++) ent[k] = (char)g_wmc_iso_sec[pos + 33U + k];
                ent[nlen] = '\0';
                if (wmc_match_ps2_id_at(ent, (size_t)nlen, 1, out)) {
                    found = 1;
                    break;
                }
            }
            pos += (size_t)rlen;
        }
    }
    (void)wmc_fs_close(fd);
    return found;
}

static DFAN_MAYBE_UNUSED int wmc_copy_file_atomic(const char *src, const char *dst) {
    wmc_fs_stat_t st;
    char tmp[192];
    int fdi = -1, fdo = -1, ok = 0;
    uint64_t nrd = 0ULL, nwr = 0ULL;
    size_t p;

    if (!src || !dst) return -1;
    if (wmc_fs_stat(src, &st) != 0 || st.is_dir || st.size == 0ULL || st.size > 65536ULL) {
        return -1;
    }
    if (wmc_strlen(dst) + 5U >= sizeof(tmp)) return -1;

    p = wmc_str_append(tmp, sizeof(tmp), 0U, dst);
    (void)wmc_str_append(tmp, sizeof(tmp), p, ".tmp");

    if (wmc_fs_open(src, WMC_FS_O_RDONLY, &fdi, 0U) != 0 || fdi < 0) return -1;
    if (wmc_fs_open(tmp, WMC_FS_O_WRONLY | WMC_FS_O_CREAT | WMC_FS_O_TRUNC, &fdo, 0666ULL) != 0 || fdo < 0) {
        (void)wmc_fs_close(fdi);
        return -1;
    }

    ok = 1;
    while (wmc_fs_read(fdi, g_wmc_iso_sec, sizeof(g_wmc_iso_sec), &nrd) == 0 && nrd > 0ULL) {
        nwr = 0ULL;
        if (wmc_fs_write(fdo, g_wmc_iso_sec, nrd, &nwr) != 0 || nwr != nrd) {
            ok = 0;
            break;
        }
    }
    (void)wmc_fs_close(fdo);
    (void)wmc_fs_close(fdi);

    if (!ok) {
        (void)wmc_fs_unlink(tmp);
        return -1;
    }
    if (wmc_fs_rename(tmp, dst) != 0) {
        (void)wmc_fs_unlink(tmp);
        return -1;
    }
    return 0;
}

static DFAN_MAYBE_UNUSED void wmc_ps2_ensure_config(const char *iso_path) {
    static const char *const k_cfg_dirs[5] = {
        "/dev_hdd0/game/PS2CONFIG/USRDIR/CONFIG/CUSTOM/",
        "/dev_hdd0/game/PS2CONFIG/USRDIR/CONFIG/NET/",
        "/dev_hdd0/game/PS2CONFIG/USRDIR/CONFIG/GX/",
        "/dev_hdd0/game/PS2CONFIG/USRDIR/CONFIG/SOFT/",
        "/dev_hdd0/game/PS2CONFIG/"
    };
    char cfg_dst[160], src[128], id[12];
    size_t p, i;

    if (!iso_path || wmc_strlen(iso_path) + 8U >= sizeof(cfg_dst)) return;
    p = wmc_str_append(cfg_dst, sizeof(cfg_dst), 0U, iso_path);
    (void)wmc_str_append(cfg_dst, sizeof(cfg_dst), p, ".CONFIG");
    if (wmc_fs_exists(cfg_dst)) return;

    wmc_memzero(id, sizeof(id));
    if (!wmc_ps2_id_from_name(iso_path, id) && !wmc_ps2_id_from_iso(iso_path, id)) {
        return;
    }

    for (i = 0U; i < 5U; i++) {
        p = wmc_str_append(src, sizeof(src), 0U, k_cfg_dirs[i]);
        p = wmc_str_append(src, sizeof(src), p, id);
        (void)wmc_str_append(src, sizeof(src), p, ".CONFIG");
        if (wmc_fs_exists(src)) {
            (void)wmc_copy_file_atomic(src, cfg_dst);
            return;
        }
    }
}
#endif /* !XMB_PROXY_MODULE */

static DFAN_MAYBE_UNUSED int wmc_cmd_mount_iso(const char *path) {
    wmc_fs_stat_t st;
    int rc = DFAN_ERR_ARG;

    if (!path || path[0] != '/') return DFAN_ERR_ARG;
    if (wmc_fs_stat(path, &st) != 0) return DFAN_ERR_ARG;

    (void)wmc_cmd_unmount_internal(0);

    if (st.is_dir) {
        (void)wmc_cobra_map_path("/dev_bdvd", path);
        (void)wmc_cobra_map_path("/app_home", path);
        wmc_sleep_us(2500U);
        wmc_send_fake_insert();
        return DFAN_OK;
    }

    if (wmc_stristr(path, "/PSPISO/") || wmc_ends_with_ci(path, ".cso")) {
        char tid[16];
        int fd = -1;
        uint64_t nrd = 0;
        wmc_memzero(tid, sizeof(tid));
        if (!wmc_ends_with_ci(path, ".cso") && wmc_fs_open(path, WMC_FS_O_RDONLY, &fd, 0U) == 0) {
            if (wmc_fs_lseek(fd, (int64_t)0x8373, NULL) == 0 &&
                wmc_fs_read(fd, tid, 10ULL, &nrd) == 0 && nrd == 10ULL) {
                tid[10] = '\0';
            }
            (void)wmc_fs_close(fd);
        }
        rc = (wmc_cobra_set_psp_umd(path, tid[0] ? tid : "ULES00000", 0) == 0) ? DFAN_OK : DFAN_ERR_ARG;
        if (rc == DFAN_OK) {
            wmc_sleep_us(2500U);
            wmc_send_fake_insert();
        }
        return rc;
    }

    if (wmc_stristr(path, "/PS2ISO/")) {
        unsigned int parts = wmc_collect_split_parts(path);
        wmc_scsi_track_t tr;
#ifndef XMB_PROXY_MODULE
        if (g_wmc_ps2_autocfg_en) {
            wmc_ps2_ensure_config(path);
        }
#endif
        wmc_memzero(&tr, sizeof(tr));
        tr.adr_control      = 0x14U;
        tr.track_number     = 1U;
        tr.track_start_addr = 0U;
        rc = (wmc_cobra_mount_ps2(parts, g_wmc_iso_ptrs, 1U, &tr) == 0) ? DFAN_OK : DFAN_ERR_ARG;
        if (rc == DFAN_OK) {
            wmc_sleep_us(2500U);
            wmc_send_fake_insert();
        }
        return rc;
    }

    if (wmc_stristr(path, "/PSXISO/") || wmc_stristr(path, "/PSXGAMES/")) {
        wmc_scsi_track_t tr;
        (void)wmc_str_append(g_wmc_iso_parts[0], sizeof(g_wmc_iso_parts[0]), 0, path);
        wmc_memzero(&tr, sizeof(tr));
        tr.adr_control      = 0x14U;
        tr.track_number     = 1U;
        tr.track_start_addr = 0U;
        rc = (wmc_cobra_mount_psx(g_wmc_iso_parts[0], 1U, &tr) == 0) ? DFAN_OK : DFAN_ERR_ARG;
        if (rc == DFAN_OK) {
            wmc_sleep_us(2500U);
            wmc_send_fake_insert();
        }
        return rc;
    }

    {
        unsigned int parts = wmc_collect_split_parts(path);
        rc = (wmc_cobra_mount_ps3(parts, g_wmc_iso_ptrs) == 0) ? DFAN_OK : DFAN_ERR_ARG;
        if (rc == DFAN_OK) {
            wmc_sleep_us(2500U);
            wmc_send_fake_insert();
        }
        return rc;
    }
}

#endif /* WM_COBRA_MOUNT_H */
