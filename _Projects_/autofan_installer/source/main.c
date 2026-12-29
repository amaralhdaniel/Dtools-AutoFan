/* AutoFan Installer (PSL1GHT - EP0001-AUTOFAN00_00-0000000000000000)
 *
 * Instalacao completa e limpa em /dev_hdd0 (zero escrita em /dev_flash ou /dev_blind):
 *   - Cria pastas necessarias (plugins, tmp/dfan, tmp/wmtmp, tmp/wm_icons, tmp/artemis, xmlhost, jogos)
 *   - Copia atomicamente os 5 .sprx para /dev_hdd0/plugins/ com verificacao
 *   - Instala/atualiza USLDFAN00 (AutoFan UserLand) em /dev_hdd0/game/USLDFAN00/ preservando usl.cfg/cache
 *   - Extrai PS2CFG.PAK em /dev_hdd0/game/PS2CONFIG/ (1 ajuste por jogo) para PS2 Auto Config; nao no PS3HEN
 *   - Copia 4 icones oficiais de midia para /dev_hdd0/tmp/wm_icons/ e o add-on opcional
 *     PSP_Remasters_Launcher.pkg (montagem de ISO de PSP) para /dev_hdd0/packages/
 *   - Faz backup de /dev_hdd0/boot_plugins.txt -> .bak e grava apenas /dev_hdd0/plugins/dfan_vsh.sprx
 *   - Preserva dfan.cfg (segurar TRIANGLE no inicio reseta p/ fabrica) e AUTOFAN_CLOCKS.txt
 */
#include <fcntl.h>
#include <ppu-lv2.h>
#include <sys/file.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <io/pad.h>

#include "ins_screen.h"
/* Versao mostrada na tela: vem do dfan_build.h gerado na compilacao do AutoFan (nao faz parte desta fonte) */
#ifdef INS_HAVE_BUILD_H /* definido pelo Makefile quando o arquivo existe */
#include "../../../include/dfan_build.h"
#define INS_VERSION DFAN_BUILD_DATE " " DFAN_BUILD_REV
#else
#define INS_VERSION "source build"
#endif

#define SC_SYS_POWER      379
#define SYS_REBOOT        0x8201

#define BTN_L2            0x01
#define BTN_R2            0x02
#define BTN_TRIANGLE      0x10

#define MODE_FILE         0777
#define MODE_DIR          (0040000 | MODE_FILE)

#define APP_DIR           "/dev_hdd0/game/AUTOFAN00"
#define APP_USRDIR        APP_DIR "/USRDIR"
#define USL_GAME_DIR      "/dev_hdd0/game/USLDFAN00"
#define PS2CFG_GAME_DIR   "/dev_hdd0/game/PS2CONFIG"
#define PACKAGES_DIR      "/dev_hdd0/packages"

#define PLUGINS_DIR       "/dev_hdd0/plugins"
#define TMP_DIR           "/dev_hdd0/tmp"
#define DFAN_DIR          TMP_DIR "/dfan"
#define WMTMP_DIR         TMP_DIR "/wmtmp"
#define ICONS_DIR         TMP_DIR "/wm_icons"
#define XMLHOST_DIR       "/dev_hdd0/xmlhost/game_plugin"
#define BOOT_PLUGINS      "/dev_hdd0/boot_plugins.txt"
#define BOOT_PLUGINS_TMP  "/dev_hdd0/boot_plugins.txt.tmp"
#define BOOT_PLUGINS_BAK  "/dev_hdd0/boot_plugins.txt.bak"
#define BOOT_ENTRY        "/dev_hdd0/plugins/dfan_vsh.sprx\r\n"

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

/* Texto do topo; *is_hen = 1 no PS3HEN. O Cobra nao informa a marca do CFW, so a versao dele (0x0850 = 8.5) */
static const char *detect_env(int *is_hen) {
    static char s_env[48];
    u32 ver = 0x99999999U;
    *is_hen = 0;
    if (sc8_get_version(&ver) < 0 || ver == 0x99999999U) return "COBRA NOT DETECTED";
    if (sc8_is_hen() == 0x1337) { *is_hen = 1; return "PS3HEN"; }
    if (sc8_get_mamba() == 0x666) return "CFW - MAMBA";
    snprintf(s_env, sizeof(s_env), "CFW - COBRA %X.%X", (unsigned int)((ver >> 8) & 0xFFU), (unsigned int)((ver >> 4) & 0xFU));
    return s_env;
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
    return rc;
}

static int install_userland_app(void) {
    static const char *const k_usl_files[8] = {
        "PARAM.SFO", "ICON0.PNG", "USRDIR/EBOOT.BIN", "USRDIR/bg_default.png",
        "USRDIR/ps1_titles.md", "USRDIR/ps2_titles.md", "USRDIR/psp_titles.md", "USRDIR/dfan_disc.sprx"
    };
    static const char *const k_usl_icons[5] = {
        "icon_wm_ps3.png", "icon_wm_dvd.png", "icon_wm_ps2.png", "icon_wm_psx.png", "icon_wm_psp.png"
    };
    int i, ok_cnt = 0;

    if (!file_exists(APP_USRDIR "/usldfan/USRDIR/EBOOT.BIN")) return 0;

    sysLv2FsMkdir(USL_GAME_DIR, MODE_DIR);
    sysLv2FsMkdir(USL_GAME_DIR "/USRDIR", MODE_DIR);
    sysLv2FsMkdir(USL_GAME_DIR "/USRDIR/icons", MODE_DIR);
    sysLv2FsMkdir(USL_GAME_DIR "/USRDIR/cache", MODE_DIR);

    /* Limpa artefatos legados da antiga ISO trampolim (r6) */
    sysLv2FsUnlink(USL_GAME_DIR "/USRDIR/USLDFAN00.SELF");
    sysLv2FsUnlink(USL_GAME_DIR "/USRDIR/USLDFAN00.ISO");

    for (i = 0; i < 8; i++) {
        char src[192], dst[192];
        snprintf(src, sizeof(src), APP_USRDIR "/usldfan/%s", k_usl_files[i]);
        snprintf(dst, sizeof(dst), USL_GAME_DIR "/%s", k_usl_files[i]);
        /* So PARAM.SFO, ICON0 e EBOOT decidem o resultado; fundo e indices de nomes sao opcionais */
        if (file_exists(src) && copy_file_atomic(src, dst) == 0 && i < 3) ok_cnt++;
    }
    for (i = 0; i < 5; i++) {
        char src[192], dst[192];
        snprintf(src, sizeof(src), APP_USRDIR "/icons/%s", k_usl_icons[i]);
        snprintf(dst, sizeof(dst), USL_GAME_DIR "/USRDIR/icons/%s", k_usl_icons[i]);
        if (file_exists(src)) (void)copy_file_atomic(src, dst);
    }
    return (ok_cnt >= 3) ? 1 : -1;
}

static int write_small_file(const char *dst, const u8 *data, u32 len) {
    s32 fd = -1;
    u64 nw = 0ULL;
    int ok;
    if (sysLv2FsOpen(dst, SYS_O_WRONLY | SYS_O_CREAT | SYS_O_TRUNC, &fd, MODE_FILE, NULL, 0) != 0 || fd < 0) return -1;
    ok = (sysLv2FsWrite(fd, data, len, &nw) == 0 && nw == len);
    sysLv2FsClose(fd);
    if (!ok) sysLv2FsUnlink(dst);
    return ok ? 0 : -1;
}

static u32 be32(const u8 *p) {
    return ((u32)p[0] << 24) | ((u32)p[1] << 16) | ((u32)p[2] << 8) | (u32)p[3];
}

/* Extrai PS2CFG.PAK (tools/gen_ps2cfg_pack.py): "PS2P" | u32 total | { char id[12]; u32 tamanho; dados } */
static int extract_ps2cfg_pack(const char *pack, const char *dst_dir) {
    sysFSStat st;
    s32 fd = -1;
    u64 nr = 0ULL, pos = 8ULL;
    u32 i, total = 0U;
    u8 *b;
    int rc = -1;

    if (sysLv2FsStat(pack, &st) != 0 || st.st_size < 8ULL || st.st_size > 0x400000ULL) return -1;
    b = (u8 *)malloc((size_t)st.st_size);
    if (!b) return -1;
    if (sysLv2FsOpen(pack, 0, &fd, MODE_FILE, NULL, 0) != 0 || fd < 0) goto done;
    if (sysLv2FsRead(fd, b, st.st_size, &nr) != 0 || nr != st.st_size || memcmp(b, "PS2P", 4) != 0) goto done;

    total = be32(b + 4);
    for (i = 0U; i < total; i++) {
        char dst[192];
        u32 len;
        if (st.st_size - pos < 16ULL || b[pos + 11] != 0U || memchr(b + pos, '/', 11) != NULL) goto done;
        len = be32(b + pos + 12);
        if (len > st.st_size - pos - 16ULL) goto done;
        snprintf(dst, sizeof(dst), "%s/%s.CONFIG", dst_dir, (const char *)(b + pos));
        if (write_small_file(dst, b + pos + 16, len) != 0) goto done;
        pos += 16ULL + len;
    }
    rc = (total > 0U) ? (int)total : -1;

done:
    if (fd >= 0) sysLv2FsClose(fd);
    free(b);
    return rc;
}

static int install_ps2config_db(int force_overwrite) {
    /* So o ps2_netemu do Cobra le estes ajustes: no PS3HEN nao servem */
    if (sc8_is_hen() == 0x1337) return 0;
    if (!file_exists(APP_USRDIR "/ps2config/PARAM.SFO")) return 0;
    if (!force_overwrite && file_exists(PS2CFG_GAME_DIR "/PARAM.SFO") &&
        file_exists(PS2CFG_GAME_DIR "/USRDIR/CONFIG/CUSTOM/SLUS_209.46.CONFIG")) {
        return 1; /* Ja instalado: o ultimo ajuste do pacote esta la */
    }

    sysLv2FsMkdir(PS2CFG_GAME_DIR, MODE_DIR);
    sysLv2FsMkdir(PS2CFG_GAME_DIR "/USRDIR", MODE_DIR);
    sysLv2FsMkdir(PS2CFG_GAME_DIR "/USRDIR/CONFIG", MODE_DIR);
    sysLv2FsMkdir(PS2CFG_GAME_DIR "/USRDIR/CONFIG/CUSTOM", MODE_DIR);
    (void)copy_file_atomic(APP_USRDIR "/ps2config/PARAM.SFO", PS2CFG_GAME_DIR "/PARAM.SFO");
    if (file_exists(APP_USRDIR "/ps2config/ICON0.PNG")) {
        (void)copy_file_atomic(APP_USRDIR "/ps2config/ICON0.PNG", PS2CFG_GAME_DIR "/ICON0.PNG");
    }
    return (extract_ps2cfg_pack(APP_USRDIR "/ps2config/PS2CFG.PAK", PS2CFG_GAME_DIR "/USRDIR/CONFIG/CUSTOM") > 0) ? 1 : -1;
}

static int install_optional_addons(int force_overwrite) {
    static const char *const k_pkgs[1] = {
        "PSP_Remasters_Launcher.pkg"
    };
    int i, cnt = 0;
    for (i = 0; i < 1; i++) {
        char src[192], dst[192];
        snprintf(src, sizeof(src), APP_USRDIR "/addons/%s", k_pkgs[i]);
        snprintf(dst, sizeof(dst), PACKAGES_DIR "/%s", k_pkgs[i]);
        if (!file_exists(src)) continue;
        if (force_overwrite || !file_exists(dst)) {
            if (copy_file_atomic(src, dst) == 0) cnt++;
        } else {
            cnt++;
        }
    }
    return cnt;
}

static int is_autofan_only_boot(const char *path) {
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
    return (strcmp(buf, "/dev_hdd0/plugins/dfan_vsh.sprx") == 0) ? 1 : 0;
}

static int write_boot_plugins(int *backed_up) {
    s32 fd = -1;
    u64 nwr = 0ULL;
    const u64 want = (u64)(sizeof(BOOT_ENTRY) - 1U);

    *backed_up = 0;
    if (file_exists(BOOT_PLUGINS) && !is_autofan_only_boot(BOOT_PLUGINS)) {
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

/* Tela unica: a lista cresce conforme as etapas terminam. Linha NULL e pulada; linha com FAILED sai em vermelho. */
#define LN_COUNT 8
static const char *g_env = "";
static const char *g_lines[LN_COUNT];

static void render_screen(const char *head, const char *note, const char *footer) {
    float y = 400.0f;
    int i;
    scr_begin();
    scr_text(SCR_X, 146.0f, 27.0f, SCR_COL_DIM, g_env);
    scr_text(SCR_X, 202.0f, 43.0f, SCR_COL_WHITE, "DTOOLS AUTOFAN (" INS_VERSION ")");
    scr_text(SCR_X, 312.0f, 33.0f, SCR_COL_ACCENT, head);
    for (i = 0; i < LN_COUNT; i++) {
        if (!g_lines[i]) continue;
        scr_text(SCR_X, y, 29.0f, strstr(g_lines[i], "FAILED") ? SCR_COL_ERROR : SCR_COL_WHITE, g_lines[i]);
        y += 48.0f;
    }
    y += 36.0f;
    if (note) { scr_text(SCR_X, y, 29.0f, SCR_COL_ACCENT, note); y += 48.0f; }
    scr_text(SCR_X, y, 29.0f, SCR_COL_DIM, footer);
    tiny3d_Flip();
}

static void render_step(const char *head) {
    render_screen(head, NULL, "Do not turn off the console");
}

int main(void) {
    static const char *const k_dirs[14] = {
        PLUGINS_DIR, TMP_DIR, DFAN_DIR, WMTMP_DIR, ICONS_DIR, TMP_DIR "/artemis",
        "/dev_hdd0/xmlhost", XMLHOST_DIR, "/dev_hdd0/packages",
        "/dev_hdd0/PS3ISO", "/dev_hdd0/GAMES",
        "/dev_hdd0/PS2ISO", "/dev_hdd0/PSXISO", "/dev_hdd0/PSPISO"
    };
    static const char *const k_sprx[5] = {
        "dfan_vsh.sprx", "dfan_ftp.sprx", "dfan_mount.sprx", "dfan_xmb.sprx", "artemis.sprx"
    };
    static const char *const k_icons[5] = {
        "icon_wm_ps3.png", "icon_wm_dvd.png", "icon_wm_ps2.png", "icon_wm_psx.png", "icon_wm_psp.png"
    };

    padInfo pinfo;
    padData pdata;
    u32 btn = 0U;
    int r, n, i, fails = 0, backed_up = 0;
    int force_icons = 0, reset_cfg = 0;
    int usl_res = 0, ps2c_res = 0, addons_cnt = 0, mod_fails, boot_res;
    int is_hen = 0;
    char text[72];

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

    if (btn & (BTN_L2 | BTN_R2)) force_icons = 1;
    if (btn & BTN_TRIANGLE)      reset_cfg = 1;

    if (scr_init() != 0) return -1; /* sem tela nao instala nada */
    g_env = detect_env(&is_hen);
    render_step("Preparing folders (Step 1 / 4)");

    for (i = 0; i < 14; i++) {
        sysLv2FsMkdir(k_dirs[i], MODE_DIR);
    }

    render_step("Installing AutoFan (Step 2 / 4)");
    for (i = 0; i < 5; i++) {
        char src[128], dst[128];
        snprintf(src, sizeof(src), APP_USRDIR "/plugins/%s", k_sprx[i]);
        snprintf(dst, sizeof(dst), PLUGINS_DIR "/%s", k_sprx[i]);
        if (copy_file_atomic(src, dst) != 0) fails++;
    }
    mod_fails = fails;
    g_lines[0] = (mod_fails == 0) ? "- AutoFan: installed" : "- AutoFan: FAILED";

    /* Nomes ate a r10: so apaga depois que os novos foram gravados sem erro */
    if (fails == 0) {
        sysLv2FsUnlink(PLUGINS_DIR "/wm_ftp.sprx");
        sysLv2FsUnlink(PLUGINS_DIR "/wm_mount.sprx");
        sysLv2FsUnlink(PLUGINS_DIR "/wm_xmb.sprx");
    }

    for (i = 0; i < 5; i++) {
        char src[128], dst[128];
        snprintf(src, sizeof(src), APP_USRDIR "/icons/%s", k_icons[i]);
        snprintf(dst, sizeof(dst), ICONS_DIR "/%s", k_icons[i]);
        if (force_icons || !file_exists(dst)) {
            if (copy_file_atomic(src, dst) != 0) fails++;
        }
    }

    if (fails != mod_fails) g_lines[7] = "- Disc icons: FAILED";

    render_step("Installing Userland (Step 3 / 4)");
    usl_res = install_userland_app();
    if (usl_res < 0) fails++;
    g_lines[1] = (usl_res > 0) ? "- Userland: installed"
               : (usl_res < 0) ? "- Userland: FAILED" : "- Userland: not included in this package";

    render_step(is_hen ? "Finishing (Step 4 / 4)" : "Installing PS2 game settings (Step 4 / 4)");
    ps2c_res = install_ps2config_db(force_icons);
    if (ps2c_res < 0) fails++;

    addons_cnt = install_optional_addons(force_icons);

    sysLv2FsUnlink(TMP_DIR "/dfan_clk.lock");
    sysLv2FsUnlink(TMP_DIR "/dfan_xmb_req");
    sysLv2FsUnlink(TMP_DIR "/dfan_xmb_req.tmp");
    sysLv2FsUnlink(TMP_DIR "/dfan_usl_boot");
    sysLv2FsUnlink(TMP_DIR "/dfan_usl_pwr");
    sysLv2FsUnlink(TMP_DIR "/dfan_usl_cfg");
    sysLv2FsUnlink(TMP_DIR "/turnoff");
    if (reset_cfg) {
        sysLv2FsUnlink(DFAN_DIR "/dfan.cfg");
    }

    boot_res = write_boot_plugins(&backed_up);
    if (boot_res != 0) fails++;

    g_lines[2] = (ps2c_res > 0) ? "- PS2 game settings: installed"
               : (ps2c_res < 0) ? "- PS2 game settings: FAILED"
               : is_hen ? "- PS2 game settings: not used on PS3HEN" : "- PS2 game settings: not included in this package";
    g_lines[3] = reset_cfg ? "- Your AutoFan settings: reset to default" : "- Your AutoFan settings: kept";
    g_lines[4] = (addons_cnt > 0) ? "- PSP Launcher (optional): available in Package Manager" : NULL;
    g_lines[5] = backed_up ? "- Previous boot_plugins.txt: saved as boot_plugins.txt.bak" : NULL;
    g_lines[6] = (boot_res != 0) ? "- Start with the console (boot_plugins.txt): FAILED" : NULL;

    if (fails == 0) {
        for (i = 5; i > 0; i--) {
            snprintf(text, sizeof(text), "Restarting in %d second%s...", i, (i == 1) ? "" : "s");
            render_screen("Installation complete", is_hen ? "After restarting, enable HEN to load AutoFan" : NULL, text);
            sleep(1);
        }
        lv2syscall3(SC_SYS_POWER, SYS_REBOOT, 0, 0);
        return_to_user_prog(int);
    }
    snprintf(text, sizeof(text), "%d error%s. Returning to XMB...", fails, (fails == 1) ? "" : "s");
    render_screen("Installation failed", NULL, text);
    sleep(8);
    return -1;
}
