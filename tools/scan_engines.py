#!/usr/bin/env python3
"""
scan_engines.py - Descoberta dinamica e validacao de compatibilidade de engines (r18)

Le todos os arquivos .h presentes em poll/engines/ (sem nomes fixos no codigo),
valida metadados @DFAN_ENGINE_*, dependencias @DFAN_ENGINE_REQUIRES, unicidade
de nomes/funcoes e compatibilidade real de compilacao/assinatura via gcc.

Tambem verifica se existe AUTOFAN_PRESETS.txt dentro de poll/engines/:
se presente e valido, embute os presets automaticamente na compilacao
(poll/dfan_presets_gen.h + DFAN_EMBED_PRESETS_N / DFAN_EMBED_PRESETS_SHA).

Gera automaticamente:
  - poll/dfan_engines_meta.h  (contadores, flags agregadas, presets SHA, AFL_BUILD_SHA)
  - poll/dfan_engines_gen.h   (#includes em ordem de dependencia + dfan_engines_tbl[])
  - poll/dfan_presets_gen.h  (presets embutidos de poll/engines/AUTOFAN_PRESETS.txt)
  - poll/dfan_clocks_gen.h   (clocks embutidos de poll/engines/AUTOFAN_CLOCKS.txt)
  - poll/dfan_vshfps_gen.h   (YAML embutido de poll/engines/VshFpsCounter.yaml)
  - SHA256SUMS.txt           (integridade de include/, poll/ e poll/engines/)

Uso:
  python3 scan_engines.py                 # escaneia ./poll/engines e gera headers
  python3 scan_engines.py --strict        # retorna erro se algum arquivo for rejeitado
  python3 scan_engines.py --no-gcc        # pula validacao de sintaxe/assinatura via gcc
  python3 scan_engines.py --root <pasta>  # especifica raiz do projeto
"""
import argparse
import hashlib
import os
import re
import shutil
import subprocess
import sys
import tempfile

REQUIRED_API_VER = 1
AFL_MAX_PRESETS = 12
AFL_ALVO_MIN_C100 = 5000
AFL_ALVO_MAX_C100 = 7500
AFL_TOL_MIN_C100 = 100
AFL_TOL_MAX_C100 = 1000
AFL_TOL_PADRAO_C100 = 200
AFL_BOOST_MIN_C100 = 2000
AFL_BOOST_MAX_C100 = 8000
AFL_BOOST_DEF_C100 = 2750
AFL_PS2_MIN_C100 = 2000
AFL_PS2_MAX_C100 = 10000
AFL_PURGE_JOGO_DEF_S = 120
AFL_PURGE_XMB_DEF_S = 30
AFL_PURGE_MAX_S = 300

VALID_FLAGS = {
    "0",
    "DFAN_EF_NONE",
    "DFAN_EF_PURGE",
    "DFAN_EF_BOOST",
    "DFAN_EF_GD_TREND",
    "DFAN_EF_V515",
    "DFAN_EF_SB",
    "DFAN_EF_P8",
}

VALID_EMERG_FLAGS = {
    "0",
    "DFAN_EMG_F_NONE",
    "DFAN_EMG_F_GLITCH",
    "DFAN_EMG_F_PI_BASE",
    "DFAN_EMG_F_LEGACY",
}

META_RE = re.compile(r"@DFAN_(?:ENGINE|MOTOR)_([A-Z0-9_]+)\s*(.*)$")
EMERG_META_RE = re.compile(r"@DFAN_EMERG_([A-Z0-9_]+)\s*(.*)$")
ALVO_BIAS_RE = re.compile(r"@DFAN_(?:ENGINE_)?ALVO_BIAS\s*(.*)$")
LEGACY_FLAG_MAP = {
    "DFAN_MF_NONE": "DFAN_EF_NONE",
    "DFAN_MF_PURGE": "DFAN_EF_PURGE",
    "DFAN_MF_BOOST": "DFAN_EF_BOOST",
    "DFAN_MF_GD_TREND": "DFAN_EF_GD_TREND",
    "DFAN_MF_V515": "DFAN_EF_V515",
    "DFAN_MF_SB": "DFAN_EF_SB",
    "DFAN_MF_P8": "DFAN_EF_P8",
}
NAME_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9_-]{0,14}$")
CIDENT_RE = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def parse_c100(tok: str, lo: int, hi: int, default_v: int) -> int:
    s = tok.strip().replace(",", ".")
    if not s:
        return default_v
    m = re.match(r"^[+-]?(\d+)(?:\.(\d+))?", s)
    if not m:
        return default_v
    val = int(round(float(m.group(0)) * 100.0))
    if val < lo or val > hi:
        return default_v
    return val


def calc_preset_nome(x_c100: int, c_c100: int, r_c100: int):
    """Replica afl_preset_calc_nome (nome canonico P<base>+<diff>) para deduplicacao."""
    m = c_c100 if c_c100 >= r_c100 else r_c100
    base = (x_c100 // 100)
    # Match fanlite.h sorting key: xmb, max(cell,rsx)
    return (x_c100, c_c100, r_c100, base, m)


def find_presets_file(engines_dir: str):
    if not os.path.isdir(engines_dir):
        return None
    for fn in sorted(os.listdir(engines_dir)):
        if fn.lower() == "autofan_presets.txt":
            fp = os.path.join(engines_dir, fn)
            if os.path.isfile(fp):
                return fp
    return None


def find_clocks_file(engines_dir: str):
    if not os.path.isdir(engines_dir):
        return None
    for fn in sorted(os.listdir(engines_dir)):
        if fn.lower() == "autofan_clocks.txt":
            fp = os.path.join(engines_dir, fn)
            if os.path.isfile(fp):
                return fp
    return None


def parse_clocks_file(filepath: str):
    """Le e valida poll/engines/AUTOFAN_CLOCKS.txt (linhas c.CODIGO=rsx;vram;nome)."""
    txt = open(filepath, "r", encoding="utf-8", errors="replace").read()
    lines_out = []
    warnings = []
    for lno, raw in enumerate(txt.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        if not line.lower().startswith("c.") or "=" not in line:
            warnings.append(f"clocks linha {lno}: formato invalido ignorado")
            continue
        kpart, vpart = line.split("=", 1)
        toks = [t.strip() for t in vpart.split(";")]
        if len(toks) < 2:
            warnings.append(f"clocks linha {lno}: faltam rsx;vram")
            continue
        try:
            r = int(toks[0])
            v = int(toks[1])
        except ValueError:
            warnings.append(f"clocks linha {lno}: rsx/vram nao numericos")
            continue
        if not (300 <= r <= 1200 and r % 50 == 0 and 300 <= v <= 1200 and v % 25 == 0):
            warnings.append(f"clocks linha {lno}: rsx={r}/vram={v} fora da faixa/passo")
            continue
        nm = toks[2] if len(toks) >= 3 else ""
        nm = re.sub(r'[\r\n"]', "", nm)[:56]
        key = re.sub(r"[^A-Za-z0-9._-]", "", kpart[2:])[:18]
        if not key:
            continue
        lines_out.append(f"c.{key}={r};{v};{nm}")
    canonical = "\n".join(lines_out)
    csha = hashlib.sha256(canonical.encode("utf-8")).hexdigest()[:8].upper() if lines_out else ""
    return lines_out, csha, warnings


def find_vshfps_file(engines_dir: str):
    if not os.path.isdir(engines_dir):
        return None
    for fn in sorted(os.listdir(engines_dir)):
        if fn.lower() == "vshfpscounter.yaml":
            fp = os.path.join(engines_dir, fn)
            if os.path.isfile(fp):
                return fp
    return None


def parse_vshfps_file(filepath: str):
    """Le poll/engines/VshFpsCounter.yaml preservando indentacao (remove # embed_sha antigo)."""
    raw_txt = open(filepath, "r", encoding="utf-8-sig", errors="replace").read()
    lines_out = []
    warnings = []
    for raw in raw_txt.splitlines():
        if re.match(r"^\s*#\s*embed_sha=", raw, re.IGNORECASE):
            continue
        lines_out.append(raw.rstrip("\r\n"))
    while lines_out and not lines_out[-1].strip():
        lines_out.pop()
    if not lines_out:
        warnings.append("VshFpsCounter.yaml vazio")
        return [], "", warnings
    if not any("overlay:" in ln for ln in lines_out):
        warnings.append("VshFpsCounter.yaml sem secao 'overlay:'")
    canonical = "\n".join(lines_out)
    vsha = hashlib.sha256(canonical.encode("utf-8")).hexdigest()[:8].upper()
    return lines_out, vsha, warnings


def parse_presets_file(filepath: str):
    """Le e valida poll/engines/AUTOFAN_PRESETS.txt (# @DEF + 9 ou 11 colunas; minimo 5)."""
    txt = open(filepath, "r", encoding="utf-8", errors="replace").read()
    presets = []
    warnings = []
    seen_keys = {}
    defs = {}
    p8_presets = []

    for lno, raw in enumerate(txt.splitlines(), 1):
        line = raw.strip()
        if not line:
            continue
        if line.startswith("#"):
            mdef = re.match(r"^#\s*@DEF\s+(.*)$", line, re.IGNORECASE)
            if mdef:
                for pair in mdef.group(1).split(";"):
                    pair = pair.strip()
                    if "=" not in pair:
                        continue
                    k, v = pair.split("=", 1)
                    defs[k.strip().lower()] = v.strip()
                continue
            mp8 = re.match(r"^#\s*@P8\s+(.*)$", line, re.IGNORECASE)
            if mp8:
                ptoks = [t.strip() for t in mp8.group(1).split(";")]
                if len(ptoks) >= 5:
                    eng_nm = re.sub(r"[^A-Za-z0-9_-]", "", ptoks[0])[:15]
                    pr_nm  = re.sub(r'[\r\n"]', "", ptoks[1])[:23]
                    pvals  = [x.strip() for x in ptoks[2].split(",")]
                    if eng_nm and pr_nm and len(pvals) == 8:
                        try:
                            pi8 = [max(-32000, min(32000, int(x))) for x in pvals]
                            bias_v = parse_c100(ptoks[3], -400, 400, 0)
                            mods_v = int(ptoks[4].strip(), 0) & 0xFF
                            if len(p8_presets) < 32:
                                p8_presets.append({
                                    "engine": eng_nm,
                                    "nome": pr_nm,
                                    "p": pi8,
                                    "bias_c100": bias_v,
                                    "mods": mods_v,
                                })
                        except ValueError:
                            warnings.append(f"linha {lno}: @P8 valores invalidos")
                else:
                    warnings.append(f"linha {lno}: @P8 formato esperado ENG;NOME;p0..p7;bias;mods")
            continue
        toks = [t.strip() for t in line.split(";")]
        if len(toks) < 5:
            warnings.append(f"linha {lno}: colunas insuficientes ({len(toks)} < 5)")
            continue
        x = parse_c100(toks[1], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0)
        c = parse_c100(toks[2], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0)
        r = parse_c100(toks[3], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0)
        tl = parse_c100(toks[4], AFL_TOL_MIN_C100, AFL_TOL_MAX_C100, AFL_TOL_PADRAO_C100)
        if x < AFL_ALVO_MIN_C100 or c < AFL_ALVO_MIN_C100 or r < AFL_ALVO_MIN_C100:
            warnings.append(f"linha {lno}: alvos fora de 50..75 C ({toks[1]}/{toks[2]}/{toks[3]})")
            continue
        b = parse_c100(toks[5], AFL_BOOST_MIN_C100, AFL_BOOST_MAX_C100, AFL_BOOST_DEF_C100) if len(toks) >= 6 else AFL_BOOST_DEF_C100
        b = ((b + 5) // 10) * 10
        pm = 1 if (len(toks) >= 8 and toks[7].startswith("1")) else 0
        if pm and len(toks) >= 7:
            p2 = parse_c100(toks[6], AFL_PS2_MIN_C100, AFL_PS2_MAX_C100, AFL_PS2_MIN_C100)
            p2 = ((p2 + 5) // 10) * 10
        else:
            p2 = 0
        pd = 1 if (len(toks) >= 9 and toks[8].startswith("1")) else 0
        try:
            pj = max(0, min(AFL_PURGE_MAX_S, int(toks[9]))) if len(toks) >= 10 and toks[9] else AFL_PURGE_JOGO_DEF_S
        except ValueError:
            pj = AFL_PURGE_JOGO_DEF_S
        try:
            px = max(0, min(AFL_PURGE_MAX_S, int(toks[10]))) if len(toks) >= 11 and toks[10] else AFL_PURGE_XMB_DEF_S
        except ValueError:
            px = AFL_PURGE_XMB_DEF_S

        nm_raw = re.sub(r"[^A-Za-z0-9_+-]", "", toks[0])[:15] or f"P{x // 100}"
        item = {
            "nome": nm_raw,
            "xmb_c100": x,
            "cell_c100": c,
            "rsx_c100": r,
            "tol_c100": tl,
            "boost_c100": b,
            "ps2_c100": p2,
            "ps2_manual": pm,
            "padrao": pd,
            "purge_jogo_s": pj,
            "purge_xmb_s": px,
        }
        key = (x, c, r)
        if key in seen_keys:
            presets[seen_keys[key]] = item
        elif len(presets) < AFL_MAX_PRESETS:
            seen_keys[key] = len(presets)
            presets.append(item)
        else:
            warnings.append(f"linha {lno}: limite maximo de {AFL_MAX_PRESETS} presets atingido")

    # Garante exatamente 1 preset padrao
    if presets:
        pd_idx = -1
        for i, pr in enumerate(presets):
            if pr["padrao"]:
                if pd_idx < 0:
                    pd_idx = i
                else:
                    pr["padrao"] = 0
        if pd_idx < 0:
            presets[-1]["padrao"] = 1

    canonical = "".join(
        f"{p['xmb_c100']};{p['cell_c100']};{p['rsx_c100']};{p['tol_c100']};"
        f"{p['boost_c100']};{p['ps2_c100']};{p['ps2_manual']};{p['padrao']};"
        f"{p['purge_jogo_s']};{p['purge_xmb_s']}\n"
        for p in presets
    )
    def_norm = None
    if defs:
        def _gi(k, lo, hi, dv):
            try:
                v = int(defs.get(k, dv))
                return max(lo, min(hi, v))
            except ValueError:
                return dv
        def _gc(k, lo, hi, dv):
            return parse_c100(defs[k], lo, hi, dv) if k in defs else dv
        def _gclk(k, step, dv):
            try:
                v = int(defs.get(k, dv))
                if v == 0:
                    return 0
                if 300 <= v <= 1200 and (v % step) == 0:
                    return v
            except ValueError:
                pass
            return dv
        enm = re.sub(r"[^A-Za-z0-9_-]", "", defs.get("engine_nome", defs.get("engine", "")))[:15]
        def_norm = {
            "modo": _gi("modo", 1, 3, 3),
            "engine_nome": enm,
            "xmb_c100": _gc("alvo_xmb", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 6775),
            "cell_c100": _gc("alvo_cell", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 6950),
            "rsx_c100": _gc("alvo_rsx", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 7200),
            "tol_c100": _gc("tol", AFL_TOL_MIN_C100, AFL_TOL_MAX_C100, AFL_TOL_PADRAO_C100),
            "boost_c100": ((_gc("boost_max", AFL_BOOST_MIN_C100, AFL_BOOST_MAX_C100, AFL_BOOST_DEF_C100) + 5) // 10) * 10,
            "piso_modo": _gi("piso_modo", 0, 3, 1),
            "piso_c100": ((_gc("piso_pct", AFL_PS2_MIN_C100, 6510, 2550) + 5) // 10) * 10,
            "alvo_var": _gi("alvo_var", 0, 1, 1),
            "ps2_modo": _gi("ps2_modo", 0, 2, 0),
            "ps2_c100": ((_gc("ps2_fan", AFL_PS2_MIN_C100, AFL_PS2_MAX_C100, 2780) + 5) // 10) * 10,
            "kiss_purge": _gi("kiss_purge", 0, 1, 1),
            "purge_jogo_s": _gi("purge_jogo_s", 0, AFL_PURGE_MAX_S, _gi("purge_jogo", 0, AFL_PURGE_MAX_S, AFL_PURGE_JOGO_DEF_S)),
            "purge_xmb_s": _gi("purge_xmb_s", 0, AFL_PURGE_MAX_S, _gi("purge_xmb", 0, AFL_PURGE_MAX_S, AFL_PURGE_XMB_DEF_S)),
            "gravar_logs": _gi("gravar_logs", 0, 1, 0),
            "man_c100": ((_gc("manual_pct", AFL_PS2_MIN_C100, 9500, 3500) + 5) // 10) * 10,
            "man_ig_c100": ((_gc("manual_ingame", 0, 5000, _gc("manual_ig", 0, 5000, 0)) + 5) // 10) * 10,
            "clock_jogo": _gi("clock_por_jogo", 0, 1, _gi("clock_jogo", 0, 1, 0)),
            "gpu_xmb": _gclk("gpu_xmb", 50, 400),
            "vram_xmb": _gclk("vram_xmb", 25, 500),
            "gpu_jogo": _gclk("gpu_jogo", 50, 450),
            "vram_jogo": _gclk("vram_jogo", 25, 700),
            "emerg_nome": re.sub(r"[^A-Za-z0-9_-]", "", defs.get("emerg_nome", "E10"))[:15] or "E10",
            "emerg_teste": _gi("emerg_teste", 0, 1, 0),
            "emerg_atuar": _gi("emerg_atuar", 0, 1, 1),
            "emerg_desl_en": _gi("emerg_desl_en", 0, 1, 1),
            "emerg_temp_c100": _gc("emerg_temp", 5500, 8400, 8000),
            "emerg_desl_c100": _gc("emerg_desl", 5800, 8600, 8300),
        }
        if def_norm["emerg_desl_c100"] < def_norm["emerg_temp_c100"] + 100:
            def_norm["emerg_desl_c100"] = min(8600, def_norm["emerg_temp_c100"] + 100)
        canonical += "|DEF|" + ";".join(f"{k}={def_norm[k]}" for k in sorted(def_norm.keys()))
    if p8_presets:
        canonical += "|P8|" + "".join(
            f"{q['engine']};{q['nome']};{','.join(str(v) for v in q['p'])};{q['bias_c100']};{q['mods']}\n"
            for q in p8_presets
        )
    psha = hashlib.sha256(canonical.encode("utf-8")).hexdigest()[:8].upper() if (presets or def_norm or p8_presets) else ""
    return presets, def_norm, p8_presets, psha, warnings


def parse_engine_header(filepath: str):
    txt = open(filepath, "r", encoding="utf-8", errors="replace").read()
    is_helper = ("@DFAN_ENGINE_HELPER" in txt) or ("@DFAN_MOTOR_HELPER" in txt)
    meta = {}
    emeta = {}
    for line in txt.splitlines()[:80]:
        m = META_RE.search(line)
        if m:
            key = m.group(1).strip()
            val = re.sub(r"\s*\*/\s*$", "", m.group(2).strip()).strip()
            meta[key] = val
        em = EMERG_META_RE.search(line)
        if em:
            key = em.group(1).strip()
            val = re.sub(r"\s*\*/\s*$", "", em.group(2).strip()).strip()
            emeta[key] = val
        bm = ALVO_BIAS_RE.search(line)
        if bm and "ALVO_BIAS" not in meta:
            meta["ALVO_BIAS"] = re.sub(r"\s*\*/\s*$", "", bm.group(1).strip()).strip()
    return meta, emeta, is_helper, txt


def parse_emerg_flags(flag_str: str):
    if not flag_str or flag_str == "0":
        return ["DFAN_EMG_F_NONE"], None
    parts = [p.strip() for p in flag_str.split("|") if p.strip()]
    if not parts:
        return ["DFAN_EMG_F_NONE"], None
    for p in parts:
        if p not in VALID_EMERG_FLAGS:
            return None, f"flag emergencia desconhecida '{p}'"
    return parts, None


def validate_emerg_with_gcc(poll_dir: str, emerg: dict):
    gcc = shutil.which("gcc")
    if not gcc:
        return True, "gcc ausente (validacao estatica apenas)"
    step_fn = emerg["step_fn"]
    code = f"""
#include "dfan_ebase.h"
#include "engines/{emerg['filename']}"
dfan_emerg_step_fn_t _dfan_validate_emg_sig(void) {{
    dfan_emerg_step_fn_t fn = {step_fn};
    (void)dfan_ebase_ref_unused;
    return fn;
}}
"""
    with tempfile.TemporaryDirectory() as td:
        src_c = os.path.join(td, "check_emerg.c")
        with open(src_c, "w", encoding="utf-8") as f:
            f.write(code)
        for std in ("c89", "gnu99"):
            cmd = [gcc, f"-std={std}", "-fsyntax-only", "-Wall", "-Wextra", "-Werror", f"-I{poll_dir}", src_c]
            r = subprocess.run(cmd, capture_output=True, text=True)
            if r.returncode != 0:
                first_err = " | ".join(r.stderr.strip().splitlines()[:4])
                return False, f"falha gcc -std={std}: {first_err}"
    return True, "gcc C89/gnu99 OK"


def parse_flags(flag_str: str):
    if not flag_str or flag_str == "0":
        return ["DFAN_EF_NONE"], None
    parts = [p.strip() for p in flag_str.split("|") if p.strip()]
    if not parts:
        return ["DFAN_EF_NONE"], None
    mapped = []
    for p in parts:
        p_norm = LEGACY_FLAG_MAP.get(p, p)
        if p_norm not in VALID_FLAGS:
            return None, f"flag desconhecida '{p}'"
        mapped.append(p_norm)
    return mapped, None


def resolve_dep_path(engines_dir: str, poll_dir: str, dep: str):
    p1 = os.path.normpath(os.path.join(engines_dir, dep))
    if os.path.isfile(p1):
        return p1
    p2 = os.path.normpath(os.path.join(poll_dir, dep))
    if os.path.isfile(p2):
        return p2
    return None


def validate_with_gcc(poll_dir: str, engine: dict, all_by_file: dict):
    """Valida compilacao isolada + compatibilidade estrita da assinatura dfan_step_fn_t.
    Compativel com GCC 4.x (PSDK3v2 / MinGW) e GCC modernos (sem -Wpedantic)."""
    gcc = shutil.which("gcc")
    if not gcc:
        return True, "gcc ausente (validacao estatica apenas)"

    is_v515 = "DFAN_EF_V515" in engine["flags_list"]
    includes = []
    for dep in engine["requires"]:
        if dep in all_by_file:
            includes.append(f'#include "engines/{dep}"')
    includes.append(f'#include "engines/{engine["filename"]}"')
    inc_block = "\n".join(includes)

    sdut_stub = """
#define AF_SYSCON_DUT_H
typedef struct { int duty_pwm; double cell_tempD, cell_tempU, rsx_tempD, rsx_tempU; } sdut_passo_t;
typedef struct { const char *nome; int n_passos; sdut_passo_t p[10]; } sdut_tabela_t;
"""

    if is_v515:
        code = f"""{sdut_stub}
#include "dfan_kbase.h"
{inc_block}
int _dfan_validate_v515(dfan_st_t *s, const sdut_tabela_t *d) {{
    (void)dfan_kbase_ref_unused;
    dfan_init(s);
    dfan_conecta_dut_ref(s, d);
    dfan_limites(s, 20, 100);
    dfan_set_alvo_xmb(s, 67.25);
    dfan_set_sb(s, 50.0);
    dfan_set_boost_max(s, 27.5);
    (void)dfan_set_piso_jogo;
    (void)dfan_perfil_carrega;
    return dfan_passo(s, 65.0, 62.0, 69, 67.25, 67.25, 2.0, 0, 0);
}}
"""
    else:
        step_fn = engine["step_fn"]
        p8_meta = engine.get("p8_meta", "")
        p8_chk = f"    const dfan_p8_meta_t *pm = &{p8_meta}; (void)pm;" if p8_meta else ""
        code = f"""{sdut_stub}
#include "dfan_kbase.h"
{inc_block}
dfan_step_fn_t _dfan_validate_sig(void) {{
    dfan_step_fn_t fn = {step_fn};
{p8_chk}
    (void)dfan_kbase_ref_unused;
    return fn;
}}
"""

    stds = ["c89", "gnu99"]
    extra_w = ["-Wall", "-Wextra", "-Werror"]

    with tempfile.TemporaryDirectory() as td:
        src_c = os.path.join(td, "check_engine.c")
        with open(src_c, "w", encoding="utf-8") as f:
            f.write(code)
        for std in stds:
            cmd = [gcc, f"-std={std}", "-fsyntax-only"] + extra_w + [f"-I{poll_dir}", src_c]
            r = subprocess.run(cmd, capture_output=True, text=True)
            if r.returncode != 0:
                first_err = " | ".join(r.stderr.strip().splitlines()[:4])
                return False, f"falha gcc -std={std}: {first_err}"
    return True, "gcc C89/gnu99 OK"


def topo_sort_engines(valid_engines: list):
    """Ordena includes respeitando @DFAN_ENGINE_REQUIRES (com desempate por prio/nome)."""
    by_fn = {m["filename"]: m for m in valid_engines}
    visited = set()
    visiting = set()
    ordered = []

    def dfs(fn):
        if fn in visited:
            return True
        if fn in visiting:
            return False
        visiting.add(fn)
        for dep in by_fn[fn]["requires"]:
            if dep in by_fn:
                if not dfs(dep):
                    return False
        visiting.remove(fn)
        visited.add(fn)
        ordered.append(by_fn[fn])
        return True

    for m in sorted(valid_engines, key=lambda x: (x["prio"], x["nome"])):
        if not dfs(m["filename"]):
            raise RuntimeError(f"Dependencia circular envolvendo {m['filename']}")
    return ordered


def write_generated_headers(root_dir: str, ordered_inc: list, display_list: list,
                            emerg_list: list,
                            embed_presets: list, embed_defs, embed_p8_presets: list, presets_sha: str,
                            embed_clocks: list, clocks_sha: str,
                            embed_vshfps: list, vshfps_sha: str):
    poll_dir = os.path.join(root_dir, "poll")
    has_v515 = any("DFAN_EF_V515" in m["flags_list"] for m in display_list)
    has_purge = any("DFAN_EF_PURGE" in m["flags_list"] for m in display_list)
    has_boost = any("DFAN_EF_BOOST" in m["flags_list"] for m in display_list)
    p8_count_eng = sum(1 for m in display_list if "DFAN_EF_P8" in m["flags_list"])
    has_p8 = p8_count_eng > 0

    default_idx = 0
    if display_list:
        default_idx = max(range(len(display_list)), key=lambda i: (display_list[i]["prio"], display_list[i]["nome"]))
        if embed_defs and embed_defs.get("engine_nome"):
            want_e = embed_defs["engine_nome"].lower()
            for idx_e, m_e in enumerate(display_list):
                if m_e["nome"].lower() == want_e:
                    default_idx = idx_e
                    break

    # 1. poll/dfan_engines_gen.h
    gen_lines = [
        "/* ============================================================================",
        " * dfan_engines_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_ENGINES_GEN_H",
        "#define DFAN_ENGINES_GEN_H",
        "",
    ]
    for m in ordered_inc:
        if "DFAN_EF_V515" in m["flags_list"]:
            gen_lines.append(f'/* Engine V515 detectado: engines/{m["filename"]} (incluido via DFAN_V515_INCLUDE) */')
        else:
            gen_lines.append(f'#include "engines/{m["filename"]}"')
    gen_lines.append("")

    if display_list:
        gen_lines.append("static const dfan_engine_desc_t dfan_engines_tbl[DFAN_ENG_COUNT] = {")
        p8_slot_cur = 0
        for m in display_list:
            fn_expr = "(dfan_step_fn_t)0" if ("DFAN_EF_V515" in m["flags_list"]) else m["step_fn"]
            flags_expr = " | ".join(m["flags_list"])
            desc_esc = m["desc"].replace("\\", "\\\\").replace('"', '\\"')
            bias_v = m.get("bias_c100", 0)
            if "DFAN_EF_P8" in m["flags_list"] and m.get("p8_meta"):
                slot_v = p8_slot_cur
                p8_slot_cur += 1
                meta_expr = f'&{m["p8_meta"]}'
            else:
                slot_v = -1
                meta_expr = "(const dfan_p8_meta_t *)0"
            gen_lines.append(
                f'    {{ "{m["nome"]}", "{desc_esc}", ({flags_expr}), {m["prio"]}, {fn_expr}, {bias_v}, {slot_v}, {meta_expr} }},'
            )
        gen_lines.append("};")
    else:
        gen_lines.append("/* Nenhum engine presente em poll/engines/ */")

    gen_lines += ["", "#endif /* DFAN_ENGINES_GEN_H */", ""]
    gen_path = os.path.join(poll_dir, "dfan_engines_gen.h")
    with open(gen_path, "w", encoding="utf-8") as f:
        f.write("\n".join(gen_lines))

    # 1b. poll/dfan_emerg_gen.h
    emg_default_idx = 0
    if emerg_list:
        emg_default_idx = max(range(len(emerg_list)), key=lambda i: (emerg_list[i]["prio"], emerg_list[i]["nome"]))
        if embed_defs and embed_defs.get("emerg_nome"):
            want_em = embed_defs["emerg_nome"].lower()
            for idx_em, m_em in enumerate(emerg_list):
                if m_em["nome"].lower() == want_em:
                    emg_default_idx = idx_em
                    break
    eg_lines = [
        "/* ============================================================================",
        " * dfan_emerg_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_EMERG_GEN_H",
        "#define DFAN_EMERG_GEN_H",
        "",
    ]
    for em in emerg_list:
        eg_lines.append(f'#include "engines/{em["filename"]}"')
    eg_lines.append("")
    if emerg_list:
        eg_lines.append("static const dfan_emerg_desc_t dfan_emergs_tbl[DFAN_EMERG_COUNT] = {")
        for em in emerg_list:
            flags_expr = " | ".join(em["flags_list"])
            desc_esc = em["desc"].replace("\\", "\\\\").replace('"', '\\"')
            eg_lines.append(
                f'    {{ "{em["nome"]}", "{desc_esc}", ({flags_expr}), {em["prio"]}, {em["step_fn"]} }},'
            )
        eg_lines.append("};")
    else:
        eg_lines.append("/* Nenhum engine de emergencia em poll/engines/ (usa fallback base) */")
    eg_lines += ["", "#endif /* DFAN_EMERG_GEN_H */", ""]
    with open(os.path.join(poll_dir, "dfan_emerg_gen.h"), "w", encoding="utf-8") as f:
        f.write("\n".join(eg_lines))

    # 2. poll/dfan_presets_gen.h (embute poll/engines/AUTOFAN_PRESETS.txt se existir)
    pr_lines = [
        "/* ============================================================================",
        " * dfan_presets_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_PRESETS_GEN_H",
        "#define DFAN_PRESETS_GEN_H",
        "",
    ]
    if embed_presets:
        pr_lines += [
            "typedef struct {",
            "    unsigned short xmb_c100;",
            "    unsigned short cell_c100;",
            "    unsigned short rsx_c100;",
            "    unsigned short tol_c100;",
            "    unsigned short boost_c100;",
            "    unsigned short ps2_c100;",
            "    unsigned char  ps2_manual;",
            "    unsigned char  padrao;",
            "    unsigned short purge_jogo_s;",
            "    unsigned short purge_xmb_s;",
            "} dfan_embed_preset_t;",
            "",
            "static const dfan_embed_preset_t dfan_embed_presets[DFAN_EMBED_PRESETS_N] = {",
        ]
        for p in embed_presets:
            pr_lines.append(
                f"    {{ {p['xmb_c100']}U, {p['cell_c100']}U, {p['rsx_c100']}U, {p['tol_c100']}U, "
                f"{p['boost_c100']}U, {p['ps2_c100']}U, {p['ps2_manual']}U, {p['padrao']}U, "
                f"{p['purge_jogo_s']}U, {p['purge_xmb_s']}U }}, /* {p['nome']} */"
            )
        pr_lines.append("};")
    else:
        pr_lines.append("/* Nenhum AUTOFAN_PRESETS.txt embutido (usa padrao de fabrica) */")
    if embed_defs:
        d = embed_defs
        pr_lines += [
            "",
            "typedef struct {",
            "    unsigned char  modo;",
            "    char           engine_nome[16];",
            "    unsigned short xmb_c100;",
            "    unsigned short cell_c100;",
            "    unsigned short rsx_c100;",
            "    unsigned short tol_c100;",
            "    unsigned short boost_c100;",
            "    unsigned char  piso_modo;",
            "    unsigned short piso_c100;",
            "    unsigned char  alvo_var;",
            "    unsigned char  ps2_modo;",
            "    unsigned short ps2_c100;",
            "    unsigned char  kiss_purge;",
            "    unsigned short purge_jogo_s;",
            "    unsigned short purge_xmb_s;",
            "    unsigned char  gravar_logs;",
            "    unsigned short man_c100;",
            "    unsigned short man_ig_c100;",
            "    unsigned char  clock_jogo;",
            "    unsigned short gpu_xmb;",
            "    unsigned short vram_xmb;",
            "    unsigned short gpu_jogo;",
            "    unsigned short vram_jogo;",
            "    char           emerg_nome[16];",
            "    unsigned short emerg_temp_c100;",
            "    unsigned short emerg_desl_c100;",
            "    unsigned char  emerg_teste;",
            "    unsigned char  emerg_atuar;",
            "    unsigned char  emerg_desl_en;",
            "} dfan_embed_defaults_t;",
            "",
            "static const dfan_embed_defaults_t dfan_embed_defaults = {",
            f'    {d["modo"]}U, "{d["engine_nome"]}", {d["xmb_c100"]}U, {d["cell_c100"]}U, {d["rsx_c100"]}U, {d["tol_c100"]}U, '
            f'{d["boost_c100"]}U, {d["piso_modo"]}U, {d["piso_c100"]}U, {d["alvo_var"]}U, {d["ps2_modo"]}U, {d["ps2_c100"]}U, '
            f'{d["kiss_purge"]}U, {d["purge_jogo_s"]}U, {d["purge_xmb_s"]}U, {d["gravar_logs"]}U, '
            f'{d["man_c100"]}U, {d["man_ig_c100"]}U, {d["clock_jogo"]}U, '
            f'{d["gpu_xmb"]}U, {d["vram_xmb"]}U, {d["gpu_jogo"]}U, {d["vram_jogo"]}U, '
            f'"{d["emerg_nome"]}", {d["emerg_temp_c100"]}U, {d["emerg_desl_c100"]}U, '
            f'{d["emerg_teste"]}U, {d["emerg_atuar"]}U, {d["emerg_desl_en"]}U',
            "};",
        ]
    if embed_p8_presets:
        pr_lines += [
            "",
            "typedef struct {",
            "    char          engine[16];",
            "    char          nome[24];",
            "    short         p[8];",
            "    short         bias_c100;",
            "    unsigned char mods;",
            "} dfan_embed_p8_preset_t;",
            "",
            "static const dfan_embed_p8_preset_t dfan_embed_p8_presets[DFAN_EMBED_P8_PRESETS_N] = {",
        ]
        for q in embed_p8_presets:
            p_str = ", ".join(str(v) for v in q["p"])
            nm_e = q["nome"].replace("\\", "\\\\").replace('"', '\\"')
            pr_lines.append(
                f'    {{ "{q["engine"]}", "{nm_e}", {{ {p_str} }}, {q["bias_c100"]}, 0x{q["mods"]:02X}U }},'
            )
        pr_lines.append("};")
    pr_lines += ["", "#endif /* DFAN_PRESETS_GEN_H */", ""]
    pr_path = os.path.join(poll_dir, "dfan_presets_gen.h")
    with open(pr_path, "w", encoding="utf-8") as f:
        f.write("\n".join(pr_lines))

    # 2b. poll/dfan_clocks_gen.h (embute poll/engines/AUTOFAN_CLOCKS.txt se existir)
    ck_lines = [
        "/* ============================================================================",
        " * dfan_clocks_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_CLOCKS_GEN_H",
        "#define DFAN_CLOCKS_GEN_H",
        "",
    ]
    if embed_clocks:
        ck_lines.append("static const char * const dfan_embed_clocks[DFAN_EMBED_CLOCKS_N] = {")
        for cl in embed_clocks:
            esc = cl.replace("\\", "\\\\").replace('"', '\\"')
            ck_lines.append(f'    "{esc}",')
        ck_lines.append("};")
    else:
        ck_lines.append("/* Nenhum AUTOFAN_CLOCKS.txt embutido */")
    ck_lines += ["", "#endif /* DFAN_CLOCKS_GEN_H */", ""]
    ck_path = os.path.join(poll_dir, "dfan_clocks_gen.h")
    with open(ck_path, "w", encoding="utf-8") as f:
        f.write("\n".join(ck_lines))

    # 2c. poll/dfan_vshfps_gen.h (embute poll/engines/VshFpsCounter.yaml se existir)
    vf_lines = [
        "/* ============================================================================",
        " * dfan_vshfps_gen.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_VSHFPS_GEN_H",
        "#define DFAN_VSHFPS_GEN_H",
        "",
    ]
    if embed_vshfps:
        vf_lines.append("static const char * const dfan_embed_vshfps[DFAN_EMBED_VSHFPS_N] = {")
        for vl in embed_vshfps:
            esc = vl.replace("\\", "\\\\").replace('"', '\\"')
            vf_lines.append(f'    "{esc}",')
        vf_lines.append("};")
    else:
        vf_lines.append("/* Nenhum VshFpsCounter.yaml embutido */")
    vf_lines += ["", "#endif /* DFAN_VSHFPS_GEN_H */", ""]
    vf_path = os.path.join(poll_dir, "dfan_vshfps_gen.h")
    with open(vf_path, "w", encoding="utf-8") as f:
        f.write("\n".join(vf_lines))

    # 3. Compute TREE_SHA256 over include/ + poll/ (excluding dfan_engines_meta.h)
    src_hashes = []
    for sub in ("include", "poll"):
        sub_dir = os.path.join(root_dir, sub)
        if not os.path.isdir(sub_dir):
            continue
        for r, _, files in os.walk(sub_dir):
            for fn in files:
                full = os.path.join(r, fn)
                rel = os.path.relpath(full, root_dir).replace("\\", "/")
                if rel == "poll/dfan_engines_meta.h" or rel.endswith("README_ENGINE_API.txt"):
                    continue
                src_hashes.append((rel, sha256_file(full)))
    src_hashes.sort()
    base_tree = hashlib.sha256("".join(f"{h}  {rel}\n" for rel, h in src_hashes).encode("utf-8")).hexdigest()
    build_sha = base_tree[:12].upper()

    v515_inc = ""
    for m in ordered_inc:
        if "DFAN_EF_V515" in m["flags_list"]:
            v515_inc = f'engines/{m["filename"]}'
            break

    # 4. poll/dfan_engines_meta.h
    meta_lines = [
        "/* ============================================================================",
        " * dfan_engines_meta.h - GERADO AUTOMATICAMENTE POR scan_engines.py (NAO EDITAR)",
        " * ============================================================================ */",
        "#ifndef DFAN_ENGINES_META_H",
        "#define DFAN_ENGINES_META_H",
        "",
        f'#define AFL_BUILD_SHA          "{build_sha}"',
        f"#define DFAN_ENG_COUNT         {len(display_list)}",
        f"#define DFAN_ENG_DEFAULT_IDX   {default_idx}",
        f"#define DFAN_EMERG_COUNT       {len(emerg_list)}",
        f"#define DFAN_EMERG_DEFAULT_IDX {emg_default_idx}",
        f"#define DFAN_HAS_V515          {1 if has_v515 else 0}",
        f"#define DFAN_HAS_PURGE         {1 if has_purge else 0}",
        f"#define DFAN_HAS_BOOST         {1 if has_boost else 0}",
        f"#define DFAN_HAS_P8            {1 if has_p8 else 0}",
        f"#define DFAN_P8_COUNT_ENG      {p8_count_eng}",
        f"#define DFAN_EMBED_PRESETS_N   {len(embed_presets)}",
        f"#define DFAN_EMBED_P8_PRESETS_N {len(embed_p8_presets)}",
        f"#define DFAN_HAS_EMBED_DEFAULTS {1 if embed_defs else 0}",
        f'#define DFAN_EMBED_PRESETS_SHA "{presets_sha}"',
        f"#define DFAN_HAS_EMBED_CLOCKS  {1 if embed_clocks else 0}",
        f"#define DFAN_EMBED_CLOCKS_N    {len(embed_clocks)}",
        f'#define DFAN_EMBED_CLOCKS_SHA  "{clocks_sha}"',
        f"#define DFAN_HAS_EMBED_VSHFPS  {1 if embed_vshfps else 0}",
        f"#define DFAN_EMBED_VSHFPS_N    {len(embed_vshfps)}",
        f'#define DFAN_EMBED_VSHFPS_SHA  "{vshfps_sha}"',
    ]
    if v515_inc:
        meta_lines.append(f'#define DFAN_V515_INCLUDE      "{v515_inc}"')
    meta_lines += ["", "#endif /* DFAN_ENGINES_META_H */", ""]

    meta_path = os.path.join(poll_dir, "dfan_engines_meta.h")
    with open(meta_path, "w", encoding="utf-8") as f:
        f.write("\n".join(meta_lines))

    # 5. SHA256SUMS.txt
    src_hashes.append(("poll/dfan_engines_meta.h", sha256_file(meta_path)))
    src_hashes.sort()
    final_tree = hashlib.sha256("".join(f"{h}  {rel}\n" for rel, h in src_hashes).encode("utf-8")).hexdigest()
    names_str = ",".join(m["nome"] for m in display_list) if display_list else "NONE"
    sums = [
        f"# Dtools AutoFan r18 - Manifesto Dinamico (engines: {names_str} | presets_embutidos: {len(embed_presets)})",
        f"# AFL_BUILD_SHA={build_sha}",
        f"# TREE_SHA256={final_tree}",
    ] + [f"{h}  {rel}" for rel, h in src_hashes]
    with open(os.path.join(root_dir, "SHA256SUMS.txt"), "w", encoding="utf-8") as f:
        f.write("\n".join(sums) + "\n")

    return build_sha, final_tree


def sync_min_fanspeed_from_fancontrol(poll_dir: str):
    """Sincroniza AFL_BOOST_MIN_C100 / AFL_PS2_MIN_C100 com MIN_FANSPEED de poll/fancontrol.h."""
    global AFL_BOOST_MIN_C100, AFL_PS2_MIN_C100
    fc_path = os.path.join(poll_dir, "fancontrol.h")
    if os.path.isfile(fc_path):
        txt = open(fc_path, "r", encoding="utf-8", errors="replace").read()
        m = re.search(r"^\s*#define\s+MIN_FANSPEED\s+\(?\s*(\d+)\s*\)?", txt, re.M)
        if m:
            v = max(16, min(40, int(m.group(1)))) * 100
            AFL_BOOST_MIN_C100 = v
            AFL_PS2_MIN_C100 = v


def scan_and_generate(root_dir: str, use_gcc: bool = True, strict: bool = False):
    poll_dir = os.path.join(root_dir, "poll")
    sync_min_fanspeed_from_fancontrol(poll_dir)
    engines_dir = os.path.join(poll_dir, "engines")
    if not os.path.isdir(engines_dir):
        os.makedirs(engines_dir, exist_ok=True)

    # Verifica AUTOFAN_PRESETS.txt e AUTOFAN_CLOCKS.txt opcionais dentro de poll/engines/
    presets_fp = find_presets_file(engines_dir)
    embed_presets = []
    embed_defs = None
    embed_p8_presets = []
    presets_sha = ""
    presets_warns = []
    if presets_fp:
        embed_presets, embed_defs, embed_p8_presets, presets_sha, presets_warns = parse_presets_file(presets_fp)
    clocks_fp = find_clocks_file(engines_dir)
    embed_clocks = []
    clocks_sha = ""
    clocks_warns = []
    if clocks_fp:
        embed_clocks, clocks_sha, clocks_warns = parse_clocks_file(clocks_fp)
    vshfps_fp = find_vshfps_file(engines_dir)
    embed_vshfps = []
    vshfps_sha = ""
    vshfps_warns = []
    if vshfps_fp:
        embed_vshfps, vshfps_sha, vshfps_warns = parse_vshfps_file(vshfps_fp)

    candidates = sorted(fn for fn in os.listdir(engines_dir) if fn.endswith(".h"))
    parsed = {}
    parsed_emerg = {}
    helpers = set()
    rejected = []

    for fn in candidates:
        fp = os.path.join(engines_dir, fn)
        meta, emeta, is_helper, txt = parse_engine_header(fp)
        if "API" in emeta and "API" not in meta:
            try:
                eapi = int(emeta["API"])
            except ValueError:
                rejected.append((fn, f"@DFAN_EMERG_API invalido ('{emeta['API']}')"))
                continue
            if eapi != REQUIRED_API_VER:
                rejected.append((fn, f"@DFAN_EMERG_API={eapi} incompativel (esperado {REQUIRED_API_VER})"))
                continue
            enome = emeta.get("NAME", "")
            if not NAME_RE.match(enome):
                rejected.append((fn, f"@DFAN_EMERG_NAME invalido ('{enome}')"))
                continue
            eflags, eferr = parse_emerg_flags(emeta.get("FLAGS", "0"))
            if eferr:
                rejected.append((fn, f"@DFAN_EMERG_FLAGS invalido: {eferr}"))
                continue
            estep = emeta.get("STEP", "")
            if not CIDENT_RE.match(estep) or not re.search(rf"\b{re.escape(estep)}\s*\(", txt):
                rejected.append((fn, f"@DFAN_EMERG_STEP invalido ou nao encontrado ('{estep}')"))
                continue
            try:
                eprio = int(emeta.get("PRIO", "10"))
            except ValueError:
                rejected.append((fn, f"@DFAN_EMERG_PRIO invalido ('{emeta.get('PRIO')}')"))
                continue
            parsed_emerg[fn] = {
                "filename": fn,
                "filepath": fp,
                "nome": enome,
                "desc": emeta.get("DESC", enome)[:63],
                "step_fn": estep,
                "flags_list": eflags,
                "prio": eprio,
            }
            continue
        if is_helper and "API" not in meta:
            helpers.add(fn)
            continue
        if "API" not in meta:
            parsed[fn] = {"raw_no_api": True, "filename": fn, "filepath": fp}
            continue
        try:
            api_v = int(meta["API"])
        except ValueError:
            rejected.append((fn, f"@DFAN_ENGINE_API invalido ('{meta['API']}')"))
            continue
        if api_v != REQUIRED_API_VER:
            rejected.append((fn, f"@DFAN_ENGINE_API={api_v} incompativel (esperado {REQUIRED_API_VER})"))
            continue

        nome = meta.get("NAME", "")
        if not NAME_RE.match(nome):
            rejected.append((fn, f"@DFAN_ENGINE_NAME invalido ('{nome}')"))
            continue

        flags_list, ferr = parse_flags(meta.get("FLAGS", "0"))
        if ferr:
            rejected.append((fn, f"@DFAN_ENGINE_FLAGS invalido: {ferr}"))
            continue
        is_v515 = "DFAN_EF_V515" in flags_list

        step_fn = meta.get("STEP", "")
        if not is_v515:
            if not CIDENT_RE.match(step_fn):
                rejected.append((fn, f"@DFAN_ENGINE_STEP invalido ('{step_fn}')"))
                continue
            if not re.search(rf"\b{re.escape(step_fn)}\s*\(", txt):
                rejected.append((fn, f"funcao '{step_fn}' nao encontrada no arquivo"))
                continue
        else:
            step_fn = "NONE"

        try:
            prio = int(meta.get("PRIO", "50"))
        except ValueError:
            rejected.append((fn, f"@DFAN_ENGINE_PRIO invalido ('{meta.get('PRIO')}')"))
            continue

        desc = meta.get("DESC", nome)[:63]
        reqs = [r.strip() for r in meta.get("REQUIRES", "").split(",") if r.strip()]
        is_p8 = "DFAN_EF_P8" in flags_list
        p8_meta = meta.get("P8_META", "").strip()
        if is_p8:
            if not CIDENT_RE.match(p8_meta):
                rejected.append((fn, f"@DFAN_ENGINE_P8_META ausente ou invalido ('{p8_meta}')"))
                continue
            if not re.search(rf"\b{re.escape(p8_meta)}\b", txt):
                rejected.append((fn, f"simbolo P8_META '{p8_meta}' nao encontrado no arquivo"))
                continue
        else:
            p8_meta = ""
        bias_raw = meta.get("ALVO_BIAS", "").strip()
        bias_c100 = parse_c100(bias_raw, -400, 400, 0) if bias_raw else 0

        parsed[fn] = {
            "raw_no_api": False,
            "filename": fn,
            "filepath": fp,
            "nome": nome,
            "desc": desc,
            "step_fn": step_fn,
            "flags_list": flags_list,
            "prio": prio,
            "requires": reqs,
            "p8_meta": p8_meta,
            "bias_c100": bias_c100,
        }

    referenced_helpers = set()
    for fn, info in parsed.items():
        if not info.get("raw_no_api"):
            for dep in info["requires"]:
                referenced_helpers.add(dep)
    for fn in list(parsed.keys()):
        if parsed[fn].get("raw_no_api"):
            if fn in referenced_helpers:
                helpers.add(fn)
            else:
                rejected.append((fn, "sem cabecalho @DFAN_ENGINE_API (incompativel)"))
            del parsed[fn]

    seen_names = {}
    seen_fns = {}
    v515_count = 0
    stage2_valid = {}

    for fn in sorted(parsed.keys()):
        m = parsed[fn]
        missing_dep = None
        for dep in m["requires"]:
            if not resolve_dep_path(engines_dir, poll_dir, dep):
                missing_dep = dep
                break
        if missing_dep:
            rejected.append((fn, f"dependencia ausente: '{missing_dep}'"))
            continue
        if m["nome"] in seen_names:
            rejected.append((fn, f"nome duplicado '{m['nome']}' (ja em {seen_names[m['nome']]})"))
            continue
        if m["step_fn"] != "NONE" and m["step_fn"] in seen_fns:
            rejected.append((fn, f"funcao duplicada '{m['step_fn']}' (ja em {seen_fns[m['step_fn']]})"))
            continue
        if "DFAN_EF_V515" in m["flags_list"]:
            v515_count += 1
            if v515_count > 1:
                rejected.append((fn, "apenas 1 engine DFAN_EF_V515 suportado por build"))
                continue
        if "DFAN_EF_P8" in m["flags_list"]:
            p8_seen = sum(1 for x in stage2_valid.values() if "DFAN_EF_P8" in x["flags_list"])
            if p8_seen >= 8:
                rejected.append((fn, "limite maximo de 8 engines DFAN_EF_P8 por build atingido"))
                continue
        seen_names[m["nome"]] = fn
        if m["step_fn"] != "NONE":
            seen_fns[m["step_fn"]] = fn
        stage2_valid[fn] = m

    final_valid = []
    for fn in sorted(stage2_valid.keys()):
        m = stage2_valid[fn]
        dep_bad = [d for d in m["requires"] if d in parsed and d not in stage2_valid]
        if dep_bad:
            rejected.append((fn, f"depende de engine rejeitado: {dep_bad[0]}"))
            continue
        if use_gcc:
            ok, msg = validate_with_gcc(poll_dir, m, stage2_valid)
            if not ok:
                rejected.append((fn, msg))
                continue
        final_valid.append(m)

    valid_fns = {m["filename"] for m in final_valid}
    pruned = []
    for m in final_valid:
        bad_d = [d for d in m["requires"] if d in parsed and d not in valid_fns]
        if bad_d:
            rejected.append((m["filename"], f"depende de engine rejeitado no gcc: {bad_d[0]}"))
        else:
            pruned.append(m)

    emerg_valid = []
    seen_emg_names = {}
    seen_emg_fns = {}
    for fn in sorted(parsed_emerg.keys()):
        em = parsed_emerg[fn]
        if em["nome"] in seen_emg_names:
            rejected.append((fn, f"emerg nome duplicado '{em['nome']}'"))
            continue
        if em["step_fn"] in seen_emg_fns:
            rejected.append((fn, f"emerg funcao duplicada '{em['step_fn']}'"))
            continue
        if use_gcc:
            ok, msg = validate_emerg_with_gcc(poll_dir, em)
            if not ok:
                rejected.append((fn, msg))
                continue
        seen_emg_names[em["nome"]] = fn
        seen_emg_fns[em["step_fn"]] = fn
        emerg_valid.append(em)
    emerg_list = sorted(emerg_valid, key=lambda x: (x["prio"], x["nome"]))

    ordered_inc = topo_sort_engines(pruned)
    display_list = sorted(pruned, key=lambda x: (x["prio"], x["nome"]))
    build_sha, tree_sha = write_generated_headers(root_dir, ordered_inc, display_list, emerg_list, embed_presets, embed_defs, embed_p8_presets, presets_sha, embed_clocks, clocks_sha, embed_vshfps, vshfps_sha)

    print("=== scan_engines.py (Dtools AutoFan r18) ===")
    print(f"Pasta escaneada : {engines_dir}")
    print(f"Engines validos : {len(display_list)}")
    def_idx_pr = max(range(len(display_list)), key=lambda i: (display_list[i]["prio"], display_list[i]["nome"])) if display_list else 0
    if display_list and embed_defs and embed_defs.get("engine_nome"):
        _we = embed_defs["engine_nome"].lower()
        for _ie, _me in enumerate(display_list):
            if _me["nome"].lower() == _we:
                def_idx_pr = _ie
                break
    for idx, m in enumerate(display_list):
        dmark = " [PADRAO]" if (display_list and idx == def_idx_pr) else ""
        print(f"  [OK] {m['nome']:<10s} ({m['filename']:<14s}) prio={m['prio']:<3d} flags={'|'.join(m['flags_list'])}{dmark}")
    print(f"Emergencias     : {len(emerg_list)}")
    for em in emerg_list:
        emark = " [PADRAO]" if (embed_defs and em["nome"].lower() == embed_defs.get("emerg_nome", "").lower()) else ""
        print(f"  [EMG] {em['nome']:<10s} ({em['filename']:<14s}) prio={em['prio']:<3d} flags={'|'.join(em['flags_list'])}{emark}")
    if helpers:
        print(f"Helpers         : {', '.join(sorted(helpers))}")
    if presets_fp:
        print(f"Presets embutid.: {len(embed_presets)} ({os.path.basename(presets_fp)} | sha={presets_sha or 'VAZIO'})")
        for p in embed_presets:
            pmk = " [PADRAO]" if p["padrao"] else ""
            print(f"  [PRESET] {p['nome']:<8s} XMB={p['xmb_c100']/100:.2f} CELL={p['cell_c100']/100:.2f} RSX={p['rsx_c100']/100:.2f} TOL={p['tol_c100']/100:.2f} BST={p['boost_c100']/100:.1f}% PG={p['purge_jogo_s']}/{p['purge_xmb_s']}s{pmk}")
        if embed_p8_presets:
            print(f"Presets P8 (@P8): {len(embed_p8_presets)}")
            for q in embed_p8_presets:
                print(f"  [@P8] {q['engine']:<5s} {q['nome']:<18s} p={q['p']} bias={q['bias_c100']/100:+.2f}C mods=0x{q['mods']:02X}")
        for w in presets_warns:
            print(f"  [AVISO PRESET] {w}")
    else:
        print("Presets embutid.: 0 (sem AUTOFAN_PRESETS.txt em engines - usa padrao de fabrica)")
    if embed_defs:
        print(f"Defaults @DEF   : modo={embed_defs['modo']} eng={embed_defs['engine_nome'] or '-'} piso=m{embed_defs['piso_modo']}/{embed_defs['piso_c100']/100:.1f}% av={embed_defs['alvo_var']} ps2=m{embed_defs['ps2_modo']}/{embed_defs['ps2_c100']/100:.1f}% clk={embed_defs['clock_jogo']} emg={embed_defs['emerg_nome']}({embed_defs['emerg_temp_c100']/100:.0f}/{embed_defs['emerg_desl_c100']/100:.0f}C,T={embed_defs['emerg_teste']},A={embed_defs['emerg_atuar']},S={embed_defs['emerg_desl_en']})")
    if clocks_fp:
        print(f"Clocks embutidos: {len(embed_clocks)} ({os.path.basename(clocks_fp)} | sha={clocks_sha or 'VAZIO'})")
        for w in clocks_warns:
            print(f"  [AVISO CLOCKS] {w}")
    else:
        print("Clocks embutidos: 0 (sem AUTOFAN_CLOCKS.txt em engines)")
    if vshfps_fp:
        print(f"VshFpsCounter   : {len(embed_vshfps)} linhas ({os.path.basename(vshfps_fp)} | sha={vshfps_sha or 'VAZIO'})")
        for w in vshfps_warns:
            print(f"  [AVISO VSHFPS] {w}")
    else:
        print("VshFpsCounter   : 0 (sem VshFpsCounter.yaml em engines)")
    if rejected:
        print(f"Rejeitados      : {len(rejected)}")
        for fn, reason in rejected:
            print(f"  [REJEITADO] {fn}: {reason}")
    print(f"AFL_BUILD_SHA   : {build_sha}")
    print(f"TREE_SHA256     : {tree_sha}")

    if strict and rejected:
        return 2
    return 0


def main():
    ap = argparse.ArgumentParser(description="Scanner dinamico e validador de engines Dtools AutoFan r18")
    ap.add_argument("--root", default=".", help="Diretorio raiz do projeto (contendo poll/ e include/)")
    ap.add_argument("--no-gcc", action="store_true", help="Pula validacao de compilacao/assinatura via gcc")
    ap.add_argument("--strict", action="store_true", help="Retorna codigo de erro se algum .h for rejeitado")
    args = ap.parse_args()
    rc = scan_and_generate(os.path.abspath(args.root), use_gcc=not args.no_gcc, strict=args.strict)
    sys.exit(rc)


if __name__ == "__main__":
    main()
