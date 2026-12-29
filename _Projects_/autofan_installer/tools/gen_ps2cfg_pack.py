#!/usr/bin/env python3
"""gen_ps2cfg_pack.py - junta os .CONFIG de PS2 em um arquivo so para o instalador.

Uso: gen_ps2cfg_pack.py <pasta CONFIG> <saida PS2CFG.PAK>

Um ajuste por ID, na mesma ordem de busca dos modulos: CUSTOM, NET, GX, SOFT (o primeiro vence).
Formato (big-endian): "PS2P" | u32 total | total x { char id[12] com NUL; u32 tamanho; dados }
O SENTINEL fica por ultimo: o instalador usa ele para saber se a extracao terminou.
"""
import os
import re
import struct
import sys

ORDER = ("CUSTOM", "NET", "GX", "SOFT")
NAME = re.compile(r"^(S[LC][A-Z]{2}_\d{3}\.\d{2}|[A-Z]{4}_\d{3}\.\d{2})\.CONFIG$")
SENTINEL = "SLUS_209.46"
MAX_CFG = 65536


def main(src, out):
    best, total = {}, 0
    for sub in ORDER:
        for name in sorted(os.listdir(os.path.join(src, sub))):
            m = NAME.match(name.upper())
            if not m:
                sys.exit(f"[ERRO] nome fora do padrao: {sub}/{name}")
            total += 1
            if m.group(1) in best:
                continue
            with open(os.path.join(src, sub, name), "rb") as f:
                data = f.read()
            if not 0 < len(data) <= MAX_CFG:
                sys.exit(f"[ERRO] tamanho invalido: {sub}/{name}")
            best[m.group(1)] = data
    if SENTINEL not in best:
        sys.exit(f"[ERRO] {SENTINEL}.CONFIG ausente")
    ids = sorted(best, key=lambda i: (i == SENTINEL, i))
    blob = b"PS2P" + struct.pack(">I", len(ids)) + b"".join(
        i.encode() + b"\0" + struct.pack(">I", len(best[i])) + best[i] for i in ids)
    os.makedirs(os.path.dirname(os.path.abspath(out)), exist_ok=True)
    with open(out, "wb") as f:
        f.write(blob)
    print(f"[OK] PS2CFG.PAK: {len(ids)} ajustes de {total} arquivos, {len(blob)} bytes")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    main(sys.argv[1], sys.argv[2])
