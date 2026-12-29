#!/usr/bin/env python3
"""Copia para o pacote os arquivos de apoio do webMAN MOD (pasta updater, sem alterar nada).

Uso: stage_webman_files.py <updater/pkgfiles/USRDIR> <build/<CID>/USRDIR>
Fora de proposito: help.html (manual), temas, PS2CONFIG, icon_wm_root.png (troca o icone da XMB)
e libfs.sprx (substitui um modulo do sistema).
"""
import os, shutil, sys

SKIP = {"help.html", "links.html", "LANG_XX.TXT", "icon_wm_root.png"}
RES = ("netiso.sprx", "raw_iso.sprx", "wm_proxy.sprx", "wm_online_ids.txt", "wm_offline_ids.txt",
       "wm_ignore.txt", "roms_extensions.txt", "roms_paths.txt")
MIN = {"html": 24, "icons": 38, "lang": 24, "setup": 27, "res": len(RES)}


def main(src, dst):
    total = size = 0
    for d in ("html", "icons", "lang", "setup", "res"):
        names = RES if d == "res" else sorted(n for n in os.listdir(os.path.join(src, d)) if n not in SKIP)
        if len(names) < MIN[d]:
            print("[ERRO] %s: %d arquivos, esperado %d" % (d, len(names), MIN[d])); return 1
        os.makedirs(os.path.join(dst, d), exist_ok=True)
        for n in names:
            p = os.path.join(src, d, n)
            if not os.path.isfile(p) or not os.path.getsize(p):
                print("[ERRO] ausente ou vazio:", p); return 1
            shutil.copy2(p, os.path.join(dst, d, n)); total += 1; size += os.path.getsize(p)
    print("[OK] %d arquivos de apoio do webMAN (%d KB)" % (total, size // 1024))
    return 0


if __name__ == "__main__":
    sys.exit(main(*sys.argv[1:3]) if len(sys.argv) == 3 else 2)
