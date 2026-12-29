/* DTOOLS webMAN Fork Installer (PSL1GHT - EP0001-DTOOLSWM0_00-0000000000000000)
 *
 * Instalacao limpa e leve em /dev_hdd0 (zero PS2CONFIG, zero escrita em /dev_flash):
 *   - Cria pastas necessarias (plugins, LOG_TEMP, tmp/wmtmp, tmp/wm_icons, tmp/wm_res, xmlhost, jogos)
 *   - Copia atomicamente (sem hardlink) webftp_server.sprx para /dev_hdd0/plugins/ com verificacao
 *   - Copia os arquivos de apoio do webMAN MOD que faltarem: icones, paginas, idiomas, setup,
 *     netiso, raw_iso e wm_proxy (tools/stage_webman_files.py). Quem ja tem webMAN fica como esta;
 *     L2/R2 sobrescreve, menos as listas .txt de wm_res, que o usuario pode ter editado
 *   - Faz backup de /dev_hdd0/boot_plugins.txt -> .bak (se contiver outros plugins)
 *     e grava /dev_hdd0/plugins/webftp_server.sprx
 *   - Preserva /dev_hdd0/tmp/wm_config.bin (segurar TRIANGLE reseta p/ fabrica),
 *     AUTOFAN_CLOCKS.txt e AUTOFAN_PRESETS.txt
 *   - Limpa locks temporarios e reinicia o PS3 se tudo OK
 */
#include <fcntl.h>
#include <ppu-lv2.h>
#include <sys/file.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <io/pad.h>

#include "gui.h"

#define SC_SYS_POWER      379
#define SYS_REBOOT        0x8201

#define BTN_L2            0x01
#define BTN_R2            0x02
#define BTN_TRIANGLE      0x10

#define MODE_FILE         0777
#define MODE_DIR          (0040000 | MODE_FILE)

#define APP_DIR           "/dev_hdd0/game/DTOOLSWM0"
#define APP_USRDIR        APP_DIR "/USRDIR"

#define PLUGINS_DIR       "/dev_hdd0/plugins"
#define LOG_DIR           PLUGINS_DIR "/LOG_TEMP"
#define TMP_DIR           "/dev_hdd0/tmp"
#define WMTMP_DIR         TMP_DIR "/wmtmp"
#define ICONS_DIR         TMP_DIR "/wm_icons"
#define WMRES_DIR         TMP_DIR "/wm_res"
#define WMLANG_DIR        TMP_DIR "/wm_lang"
#define XMLHOST_DIR       "/dev_hdd0/xmlhost/game_plugin"
#define BOOT_PLUGINS      "/dev_hdd0/boot_plugins.txt"
#define BOOT_PLUGINS_TMP  "/dev_hdd0/boot_plugins.txt.tmp"
#define BOOT_PLUGINS_BAK  "/dev_hdd0/boot_plugins.txt.bak"
#define BOOT_ENTRY        "/dev_hdd0/plugins/webftp_server.sprx\r\n"

static int file_exists(const char *path) {
    sysFSStat st;
    return (sysLv2FsStat(path, &st) == 0);
}

static int sc8_is_hen(void) {
    lv2syscall1(8, 0x1337);
    return_to_user_prog(int);
}

static int sc8_get_version(u32 *ver) {
    lv2syscall2(8, 0x7000, (u64)ver);
    return_to_user_prog(int);
}

static int sc8_get_mamba(void) {
    lv2syscall1(8, 0x7FFF);
    return_to_user_prog(int);
}

static const char *detect_env(void) {
    u32 ver = 0x99999999U;
    if (sc8_get_version(&ver) < 0 || ver == 0x99999999U) return "NO SC8 (OFW / DISABLED)";
    if (sc8_is_hen() == 0x1337) return "PS3HEN";
    if (sc8_get_mamba() == 0x666) return "MAMBA";
    return "CFW COBRA";
}

/* Copia real byte-a-byte com gravacao atomica (.tmp -> rename) e verificacao de tamanho */
static int copy_file_atomic(const char *src, const char *dst) {
    char tmp[256];
    sysFSStat st;
    u64 src_len, pos = 0ULL;
    s32 fdi = -1, fdo = -1;
    u8 *buf = NULL;
    int rc = -1;

    if (sysLv2FsStat(src, &st) != 0) return -1;
    src_len = st.st_size;

    snprintf(tmp, sizeof(tmp), "%s.tmp", dst);
    sysLv2FsUnlink(tmp);

    if (sysLv2FsOpen(src, 0, &fdi, MODE_FILE, NULL, 0) != 0 || fdi < 0) goto done;
    if (sysLv2FsOpen(tmp, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fdo, MODE_FILE, NULL, 0) != 0 || fdo < 0) goto done;

    buf = (u8 *)malloc(0x10000);
    if (!buf) goto done;

    while (pos < src_len) {
        u64 chunk = src_len - pos;
        u64 nrd = 0ULL, nwr = 0ULL;
        if (chunk > 0x10000ULL) chunk = 0x10000ULL;
        if (sysLv2FsRead(fdi, buf, chunk, &nrd) != 0 || nrd != chunk) goto done;
        if (sysLv2FsWrite(fdo, buf, chunk, &nwr) != 0 || nwr != chunk) goto done;
        pos += chunk;
    }

    sysLv2FsClose(fdo); fdo = -1;
    sysLv2FsClose(fdi); fdi = -1;

    sysLv2FsChmod(dst, MODE_FILE);
    sysLv2FsUnlink(dst);
    if (sysLv2FsRename(tmp, dst) != 0) {
        sysLv2FsUnlink(tmp);
        goto done;
    }
    if (sysLv2FsStat(dst, &st) == 0 && st.st_size == src_len) rc = 0;

done:
    if (buf) free(buf);
    if (fdi >= 0) sysLv2FsClose(fdi);
    if (fdo >= 0) sysLv2FsClose(fdo);
    if (rc != 0) sysLv2FsUnlink(tmp);
    return rc;
}

/* Copia os arquivos de APP_USRDIR/<sub> que faltarem em dst_dir. Retorna o numero de falhas */
static int copy_dir_missing(const char *sub, const char *dst_dir, int force, int *copied) {
    char src[256], dst[256];
    sysFSDirent ent;
    u64 nrd = 0ULL;
    s32 dfd = -1;
    int fails = 0;

    snprintf(src, sizeof(src), APP_USRDIR "/%s", sub);
    if (sysLv2FsOpenDir(src, &dfd) != 0 || dfd < 0) return 1;

    while (sysLv2FsReadDir(dfd, &ent, &nrd) == 0 && nrd > 0ULL) {
        const char *ext;
        if (ent.d_name[0] == '.' || ent.d_type == 1U) continue;
        ext = strrchr(ent.d_name, '.');
        snprintf(src, sizeof(src), APP_USRDIR "/%s/%.100s", sub, ent.d_name);
        snprintf(dst, sizeof(dst), "%s/%.100s", dst_dir, ent.d_name);
        if (file_exists(dst) && (!force || (ext && strcmp(ext, ".txt") == 0))) continue;
        if (copy_file_atomic(src, dst) != 0) fails++;
        else (*copied)++;
    }
    sysLv2FsCloseDir(dfd);
    return fails;
}

static int is_fork_only_boot(const char *path) {
    char buf[256];
    s32 fd = -1;
    u64 nrd = 0ULL;
    size_t len;

    if (sysLv2FsOpen(path, 0, &fd, MODE_FILE, NULL, 0) != 0 || fd < 0) return 0;
    memset(buf, 0, sizeof(buf));
    sysLv2FsRead(fd, buf, sizeof(buf) - 1U, &nrd);
    sysLv2FsClose(fd);

    len = (size_t)nrd;
    while (len > 0U && (u8)buf[len - 1U] <= 0x20U) len--;
    buf[len] = '\0';
    return (strcmp(buf, "/dev_hdd0/plugins/webftp_server.sprx") == 0) ? 1 : 0;
}

static int write_boot_plugins(int *backed_up) {
    s32 fd = -1;
    u64 nwr = 0ULL;
    const u64 want = (u64)(sizeof(BOOT_ENTRY) - 1U);

    *backed_up = 0;
    if (file_exists(BOOT_PLUGINS) && !is_fork_only_boot(BOOT_PLUGINS)) {
        if (copy_file_atomic(BOOT_PLUGINS, BOOT_PLUGINS_BAK) == 0) *backed_up = 1;
    }

    sysLv2FsUnlink(BOOT_PLUGINS_TMP);
    if (sysLv2FsOpen(BOOT_PLUGINS_TMP, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, MODE_FILE, NULL, 0) != 0 || fd < 0) {
        return -1;
    }
    if (sysLv2FsWrite(fd, BOOT_ENTRY, want, &nwr) != 0 || nwr != want) {
        sysLv2FsClose(fd);
        sysLv2FsUnlink(BOOT_PLUGINS_TMP);
        return -1;
    }
    sysLv2FsClose(fd);
    sysLv2FsChmod(BOOT_PLUGINS, MODE_FILE);
    sysLv2FsUnlink(BOOT_PLUGINS);
    if (sysLv2FsRename(BOOT_PLUGINS_TMP, BOOT_PLUGINS) != 0) {
        sysLv2FsUnlink(BOOT_PLUGINS_TMP);
        return -1;
    }
    return 0;
}

static void render_status(const char *env, const char *l1, const char *l2, const char *l3, const char *l4) {
    cls();
    SetFontColor(0x66D9FFFF, 0x00000000);
    SetFontSize(14, 28);
    DrawString(0, 110, "DTOOLS WEBMAN FORK INSTALLER");

    SetFontColor(0xFFFFFFFF, 0x00000000);
    SetFontSize(11, 22);
    if (env) DrawString(0, 170, (char *)env);
    if (l1)  DrawString(0, 220, (char *)l1);
    if (l2)  DrawString(0, 255, (char *)l2);
    if (l3)  DrawString(0, 290, (char *)l3);
    if (l4)  DrawString(0, 340, (char *)l4);
    tiny3d_Flip();
}

int main(void) {
    static const char *const k_dirs[16] = {
        PLUGINS_DIR, LOG_DIR, TMP_DIR, WMTMP_DIR, ICONS_DIR, WMRES_DIR, WMRES_DIR "/setup", WMLANG_DIR,
        "/dev_hdd0/xmlhost", XMLHOST_DIR, "/dev_hdd0/packages",
        "/dev_hdd0/PS3ISO", "/dev_hdd0/GAMES",
        "/dev_hdd0/PS2ISO", "/dev_hdd0/PSXISO", "/dev_hdd0/PSPISO"
    };
    static const char *const k_support[5][2] = {
        { "res", WMRES_DIR }, { "setup", WMRES_DIR "/setup" }, { "lang", WMLANG_DIR },
        { "icons", ICONS_DIR }, { "html", XMLHOST_DIR }
    };

    padInfo pinfo;
    padData pdata;
    u32 btn = 0U;
    int r, n, i, fails = 0, backed_up = 0, copied = 0;
    int force = 0, reset_cfg = 0;
    const char *env_s;
    char msg1[96], msg2[96], msg3[96];

    ioPadInit(7);
    for (r = 0; r < 10; r++) {
        ioPadGetInfo(&pinfo);
        for (n = 0; n < 7; n++) {
            if (pinfo.status[n]) {
                ioPadGetData(n, &pdata);
                btn = (u32)pdata.button[3];
                break;
            }
        }
        if (btn) break;
        usleep(20000);
    }
    ioPadEnd();

    if (btn & (BTN_L2 | BTN_R2)) force = 1;
    if (btn & BTN_TRIANGLE)      reset_cfg = 1;

    Init_Graph();
    env_s = detect_env();
    render_status(env_s, "Creating directories...", "", "", "");

    for (i = 0; i < 16; i++) {
        sysLv2FsMkdir(k_dirs[i], MODE_DIR);
    }

    render_status(env_s, "Copying webftp_server.sprx...", "", "", "");
    if (copy_file_atomic(APP_USRDIR "/plugins/webftp_server.sprx",
                         PLUGINS_DIR "/webftp_server.sprx") != 0) {
        fails++;
    }

    render_status(env_s, "Copying webMAN support files...", "", "", "");
    for (i = 0; i < 5; i++) {
        fails += copy_dir_missing(k_support[i][0], k_support[i][1], force, &copied);
    }

    sysLv2FsUnlink(TMP_DIR "/turnoff");
    sysLv2FsUnlink(TMP_DIR "/wm_noscan");
    sysLv2FsUnlink(TMP_DIR "/dfan_clk.lock");
    if (reset_cfg) {
        sysLv2FsUnlink(TMP_DIR "/wm_config.bin");
    }

    if (write_boot_plugins(&backed_up) != 0) fails++;

    snprintf(msg1, sizeof(msg1), "Plugin: webftp_server.sprx | Support files: %d copied", copied);
    snprintf(msg2, sizeof(msg2), "boot_plugins.txt: OK%s", backed_up ? " (.bak saved)" : "");
    snprintf(msg3, sizeof(msg3), "wm_config.bin: %s | PS2CONFIG: NONE (LIGHT)", reset_cfg ? "RESET TO DEFAULTS" : "KEPT");

    if (fails == 0) {
        render_status(env_s, msg1, msg2, msg3, "DONE! Rebooting PS3 in 3s...");
        sleep(3);
        lv2syscall3(SC_SYS_POWER, SYS_REBOOT, 0, 0);
        return_to_user_prog(int);
    } else {
        char err[64];
        snprintf(err, sizeof(err), "FAILED (%d errors) - returning to XMB...", fails);
        render_status(env_s, msg1, msg2, msg3, err);
        sleep(5);
    }
    return fails ? -1 : 0;
}
