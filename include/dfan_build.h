/* GERADO AUTOMATICAMENTE por tools/gen_dfan_build.py - NAO EDITAR MANUALMENTE */
#ifndef DFAN_BUILD_H
#define DFAN_BUILD_H

#define DFAN_BUILD_DATE      "2026-12-23"
#define DFAN_BUILD_REV_NUM   8
#define DFAN_BUILD_REV       "r8"
#define DFAN_BUILD_HASH      "C2F75E35EB18"

/* Cabecalho curto do VSH Menu e handshake IPC */
#define DFAN_BUILD_SHORT     "build " DFAN_BUILD_DATE "-" DFAN_BUILD_REV

/* Nome padrao do instalador PKG correspondente */
#define DFAN_PKG_NAME        "AutoFan_" DFAN_BUILD_DATE "_" DFAN_BUILD_REV "_Installer.pkg"

/* Rodape da tela Web (/cpursx.ps3 e /setup.ps3) - UTF-8 bullet (U+2022) */
#define AFL_UI_RODAPE \
    "Dtools AutoFan build " DFAN_BUILD_DATE " " DFAN_BUILD_REV \
    " (" DFAN_BUILD_HASH ") \xE2\x80\xA2 Daniel Amaral (daniel.amaral5157@gmail.com)"

#endif /* DFAN_BUILD_H */
