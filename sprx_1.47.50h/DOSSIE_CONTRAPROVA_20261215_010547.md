# Dossie da Contraprova - 20261215_010547

- **Selo:** `APROVADO`
- **Duracao:** `34.48s`
- **SPRX SHA-256:** `431033068B2AB27194C0C6BC60A90D412835CE46A31BA9BA44F8F510E950D771`

## Achados por Gravidade: 0

## Etapa 1 - Classe P (Oraculo): 0 lacuna(s)

## Etapa 2 - Contratos C (UBSan) & Motores P8: 0 erro(s)
- CONTRATOS_REAIS_C_UBSAN_OK (ABI+UIUnica+ResgatePID+Teto72C+NoDeadlock+83C+Sensor+Topo2ln)
- test_p8_motores.py --no-asan: PASS

## Etapa 3 - Alta Hardness: 0 erro(s)
- Etapa 3 reexecutada com -Wstack-usage=1024 no harness x64 (shadow space Windows; build/wm intocado).
- test_p8_alto_esforco.py --estagio 3 --no-asan: PASS


# Dossie Completo de Validacao Fim-a-Fim — ps3-DTOOLS / webMAN MOD 1.47.50h MOD

- **Selo Consolidado do Pipeline:** `PENDENTE / VERIFICAR ETAPAS`
- **Gerado em:** `2026-12-15 05:07:17 UTC` (`MODO PUBLICO / GITHUB`)
- **Build ID (`AFL_BUILD_SHA`):** `3714B3B9C8A9` | **`TREE_SHA256`:** `c869b2436195f4abd11d848e38e8e9e3c0123f448fad21b6d6ccec00482016f3`
- **`.sprx` final (`stripped`):** `962720 B` | **SHA-256:** `431033068b2ab27194c0c6bc60a90d412835ce46a31ba9ba44f8f510e950d771`
- **`.sym` preservado:** `- B` | **SHA-256:** `64934ebff6b3470ca40fd4c020e61728571e0e8b793f7f03448c0132f70a1e79`
- **Memoria `PT_LOAD`:** `839.86 KB / 1024 KB` | **Log em disco no console:** `gravar_logs = 0` (**desligado por padrao**; ativar manualmente na UI apenas durante sessoes de coleta)

## Resumo Geral das Etapas (Inicio ao Fim)

| # | Etapa / Script | Escopo Principal | Status |
| :-: | :--- | :--- | :---: |
| **0** | **Camada Zero (`_0-CAMADA_ZERO.bat`)** | `C0.1`..`C0.14` (13 PASS, 0 WARN, 1 SKIP, 0 FAIL) | **`APROVADO`** |
| **1** | **Scan & Build (`_1-Make_DTOOLS-ENGINES.bat`)** | `scan_engines.py` + compilacao `ppu-lv2-gcc` (`webftp_server.sprx`) | **`APROVADO`** |
| **2** | **Pos-Build Camada 1 + P8 (`_2-Pos_Build_DTOOLS.bat`)** | `.sym` (20/20 simbolos), strip seguro + FSELF, `.sprx` e 14 baterias P8 (`c89`/`gnu99`) | **`APROVADO`** |
| **3** | **VLAB Camada 5 + RPCS3 (`Dtools_Code.py`)** | `G5.1..G5.7` binario VSH + Runner `COM_FIRMWARE` (4.93) e `SEM_FIRMWARE` | **`APROVADO`** |
| **4** | **Contratos & Alta Hardness (`_3-Auditoria_Contratos_DTOOLS.bat`)** | Classe P (Oraculo), Contratos C UBSan, Alta Hardness Estagio 3 | **`APROVADO`** |
| **5** | **Camada 4 PBT + Chaos (`_4-Engine_PBT_DTOOLS.bat`)** | Suites 1..5 (PBT multi-planta, resgate PID, metamorfica, 10.422 passos chaos, adversarial) | **`PENDENTE`** |
| **6** | **Fase D — Hardware Real (`CECHA00 / COK-001`)** | Promocao `C4 -> C5` (`D1..D5`: boot frio, HTTP+HDD, XMB->Jogo->XMB, PS2, unload) | **`PENDENTE (CONSOLE)`** |

---

## Etapa 0 — Camada Zero Detalhada (`C0.1` .. `C0.14`)

- **Contrato de Regras:** `C0_RULES_v1.1` (`regras_camada0.json`) | **Duracao:** `4.61s`
- **Resultado:** `13` PASS · `0` WARN · `1` SKIP · `0` FAIL (total `14` gates)

### 0.1 Quadro Resumo de Todos os Gates

| Gate | Area / Verificacao | Regras | Grav. PS3 | Status | Evidencia Medida |
| :--- | :--- | :--- | :---: | :---: | :--- |
| **`C0.1`** | Orcamento Estatico (.bss / Structs) | `BP-O2-01, BP-O1-04` | `S3->S4` | **`PASS`** | Estrutura .bss enxuta (slots=8, ring=16x80B, v3_campo=24B, diag~2560B) |
| **`C0.2`** | Orcamento de Pilha PPU64 (-fstack-usage) | `BP-O1-03, BP-O2-05` | `S4` | **`PASS`** | Maior frame de pilha medido=0B (limite=4096B) |
| **`C0.3`** | Guarda de Buffer HTML & UI /setup.ps3 | `BP-O2-02, BP-O2-01` | `S3->S4` | **`PASS`** | Guarda BUFFER_SIZE em runtime ativa e UI /setup.ps3 enxuta |
| **`C0.4`** | Scratch Unico de I/O (afl_io_scratch[4096]) | `BP-O2-01, BP-O3-02` | `S3` | **`PASS`** | Scratch unico afl_io_scratch[4096] consolidado (alvo estatico <= 68 KB) |
| **`C0.5`** | Concorrencia (Mutex) & snprintf Seguro | `BP-O2-04, BP-O1-01` | `S4` | **`PASS`** | Mutex balanceado por funcao e zero erros de snprintf em fanlite.h/setup.h |
| **`C0.6`** | Pureza webMAN MOD & Barramento (SB 0x14 / LV1) | `BP-O3-05, BP-O2-04` | `S4` | **`PASS`** | Zero afl_ram_permite, toggle_fps/combos nativos (sleep 3s), zero VshFpsCounter.yaml, SB 0x14 blindada (~12s/pos-15s/3-err), LV1 blindado |
| **`C0.10`** | Semantica VSH, Kernel HDD (#47766) & BPIP | `BP-O3-01, BP-O2-01, BP-O2-03, BP-O3-08` | `S4->S5` | **`PASS`** | Zero Bug #47766, zero heap/RSX/SPU no nucleo, BPIP OK (regras=regras_camada0.json) |
| **`C0.11`** | Fluxo de Controle (CFG) & Strings Seguras | `BP-O2-04, BP-O2-01, BP-O3-03` | `S3->S4` | **`PASS`** | CFG/Dados limpos no nucleo DTOOLS (0 loops sem yield, 0 strcpy/sprintf/gets) |
| **`C0.12`** | Arquitetura Cell BE / PPC64 & Flags PRX | `BP-O3-07, BP-O2-07` | `S4` | **`PASS`** | Arquitetura Cell/PPC64 limpa (0 casts desalinhados FP/u64, 0 flags PRX proibidas) |
| **`C0.13`** | Cppcheck Headless (cppcheck_vsh.xml) | `BP-O3-01, BP-O2-01, BP-O3-08` | `S3->S4` | **`SKIP`** | cppcheck nao instalado no PATH (opcional; regras prontas em cppcheck_vsh.xml) |
| **`C0.8`** | Harness C Real de Sistema (UBSan + 2000 Chaos) | `BP-O2-04, BP-O3-02, BP-O3-06` | `S4` | **`PASS`** | C08_SYS_HARNESS_OK/S01..S03=PASS/chaos=2000/mtx_locks=337/depth=0/underflow=0/san=UBSan |
| **`C0.9`** | Teste de Mutacao de Sistema (6 Mutantes) | `BP-O2-04, GOV-022` | `S4` | **`PASS`** | Mutacao de sistema: 6/6 mortos (100.0%) em 3.36s |
| **`C0.7`** | Auditoria Binaria & Disassembly PPC64 (.sprx) | `BP-O1-02, BP-O1-04, BP-O1-10` | `S4->S5` | **`PASS`** | SPRX=962720B PT_LOAD=839.9KB / imports=15 VSH OK / mtx bl=10/10 / sb_0x14=1(guardado) / sha=431033068b2a... |
| **`C0.14`** | Secoes ELF (.sym / ppu-lv2-size) & Simbolos UND | `BP-O1-04, BP-O1-10, BP-O2-07` | `S4->S5` | **`PASS`** | size: .text=656.5KB .rodata=123.7KB .data=25.3KB .bss=34.3KB (total=839.8KB/1024KB) / .eh_frame=0B / UND forte=11 weak=0 |

### 0.2 Detalhamento Tecnico de Cada Etapa da Camada Zero

#### `C0.1` — Orcamento Estatico (.bss / Structs) (`PASS` | `0.7 ms`)
- **Camada:** Pre-Build | Memoria Estatica | **Regras:** `BP-O2-01, BP-O1-04` | **Gravidade de Falha:** `S3->S4`
- **O que verifica:** Structs de diagnostico e telemetria enxutas (.bss compacto, sem campos mortos).
- **Falha no console prevenida:** Inflamento de PT_LOAD na VSH e pressao de RAM.
- **Resultado obtido:** `Estrutura .bss enxuta (slots=8, ring=16x80B, v3_campo=24B, diag~2560B)`
- **Metricas brutas:** `has_dead_steps=False` · `has_dead_resumo=False` · `has_dead_ajuda=False` · `diag_slots=8` · `diag_ring=16` · `diag_line_cap=80` · `v3_campo=24` · `est_diag_bytes=2560` · `ebase_compacted=True`

#### `C0.2` — Orcamento de Pilha PPU64 (-fstack-usage) (`PASS` | `175.5 ms`)
- **Camada:** Pre-Build | Pilha PPU64 | **Regras:** `BP-O1-03, BP-O2-05` | **Gravidade de Falha:** `S4`
- **O que verifica:** Maior frame de pilha dos motores via GCC -fstack-usage (limite 4096 B).
- **Falha no console prevenida:** Stack overflow e invasao da Red Zone (288 B) gerando DSI.
- **Resultado obtido:** `Maior frame de pilha medido=0B (limite=4096B)`
- **Metricas brutas:** `max_frame_bytes=0` · `limit_bytes=4096` · `over=[]`

#### `C0.3` — Guarda de Buffer HTML & UI /setup.ps3 (`PASS` | `1.8 ms`)
- **Camada:** Pre-Build | UI & Buffer Web | **Regras:** `BP-O2-02, BP-O2-01` | **Gravidade de Falha:** `S3->S4`
- **O que verifica:** Guarda de BUFFER_SIZE em runtime em setup.h e UI /setup.ps3 enxuta.
- **Falha no console prevenida:** Sobrescrita do buffer HTTP em /setup.ps3 e corrupcao de RAM.
- **Resultado obtido:** `Guarda BUFFER_SIZE em runtime ativa e UI /setup.ps3 enxuta`
- **Metricas brutas:** `has_ifdef_guard=False` · `has_runtime_guard=True` · `has_color_bar=False` · `has_fp8d_guide=False`

#### `C0.4` — Scratch Unico de I/O (afl_io_scratch[4096]) (`PASS` | `23.9 ms`)
- **Camada:** Pre-Build | Memoria & I/O | **Regras:** `BP-O2-01, BP-O3-02` | **Gravidade de Falha:** `S3`
- **O que verifica:** Consolidacao de buffer unico de 4 KB para disco (sem buffers legados fragmentados).
- **Falha no console prevenida:** Alocacoes extras em pilha/heap e fragmentacao de I/O em /dev_hdd0.
- **Resultado obtido:** `Scratch unico afl_io_scratch[4096] consolidado (alvo estatico <= 68 KB)`
- **Metricas brutas:** `has_unified_scratch=True` · `legacy_bufs_found=[]` · `max_fork_static_kb=68`

#### `C0.5` — Concorrencia (Mutex) & snprintf Seguro (`PASS` | `61.9 ms`)
- **Camada:** Pre-Build | Sincronizacao & Dados | **Regras:** `BP-O2-04, BP-O1-01` | **Gravidade de Falha:** `S4`
- **O que verifica:** Balanco estrito afl_mtx_lock/unlock em todo return e zero sizeof(ptr) em snprintf.
- **Falha no console prevenida:** Deadlock na thread termica/HTTP e estouro silencioso em ILP32.
- **Resultado obtido:** `Mutex balanceado por funcao e zero erros de snprintf em fanlite.h/setup.h`
- **Metricas brutas:** `has_sync_hdr=True` · `has_mtx_fn=True` · `issues=[]`

#### `C0.6` — Pureza webMAN MOD & Barramento (SB 0x14 / LV1) (`PASS` | `9.0 ms`)
- **Camada:** Pre-Build | Hardware & VSH | **Regras:** `BP-O3-05, BP-O2-04` | **Gravidade de Falha:** `S4`
- **O que verifica:** Combos/toggle_fps nativos preservados, SB 0x14 blindada (~12s/pos-15s/3-err) e yield LV1.
- **Falha no console prevenida:** Colisao no barramento I2C/SYSCON (hard freeze em load de jogo).
- **Resultado obtido:** `Zero afl_ram_permite, toggle_fps/combos nativos (sleep 3s), zero VshFpsCounter.yaml, SB 0x14 blindada (~12s/pos-15s/3-err), LV1 blindado`
- **Metricas brutas:** `ram_residuals=[]` · `sb_disabled=False` · `sb_guarded=True` · `lv1_throttled=True` · `fps_native=True` · `combos_sleep3=True` · `yaml_untouched=True`

#### `C0.10` — Semantica VSH, Kernel HDD (#47766) & BPIP (`PASS` | `72.2 ms`)
- **Camada:** Pre-Build | L1 Semantica (JSON) | **Regras:** `BP-O3-01, BP-O2-01, BP-O2-03, BP-O3-08` | **Gravidade de Falha:** `S4->S5`
- **O que verifica:** Zero cellFsTruncate(...,0), zero heap dinamico/RSX/SPU no nucleo e mutex BPIP ativo.
- **Falha no console prevenida:** Trava permanente de /dev_hdd0, ENOMEM na VSH e inversao de prioridade.
- **Resultado obtido:** `Zero Bug #47766, zero heap/RSX/SPU no nucleo, BPIP OK (regras=regras_camada0.json)`
- **Metricas brutas:** `fails=[]` · `warns=[]` · `bpip_ok=True` · `rules_src=regras_camada0.json`

#### `C0.11` — Fluxo de Controle (CFG) & Strings Seguras (`PASS` | `29.2 ms`)
- **Camada:** Pre-Build | L2/L3 CFG & Dados (JSON) | **Regras:** `BP-O2-04, BP-O2-01, BP-O3-03` | **Gravidade de Falha:** `S3->S4`
- **O que verifica:** Zero loops infinitos sem yield/usleep, zero strcpy/sprintf/gets e zero offset negativo.
- **Falha no console prevenida:** Starvation da PPU (XMB congelada) e sobrescrita de pilha na VSH.
- **Resultado obtido:** `CFG/Dados limpos no nucleo DTOOLS (0 loops sem yield, 0 strcpy/sprintf/gets)`
- **Metricas brutas:** `fails=[]`

#### `C0.12` — Arquitetura Cell BE / PPC64 & Flags PRX (`PASS` | `2.5 ms`)
- **Camada:** Pre-Build | L4 Arquitetura (JSON) | **Regras:** `BP-O3-07, BP-O2-07` | **Gravidade de Falha:** `S4`
- **O que verifica:** Zero casts desalinhados float/double/u64 (PPE Tab. 10-3) e zero flags PRX proibidas.
- **Falha no console prevenida:** Alignment Interrupt fatal no PPE e falha no ppu-lv2-prx-fixup.
- **Resultado obtido:** `Arquitetura Cell/PPC64 limpa (0 casts desalinhados FP/u64, 0 flags PRX proibidas)`
- **Metricas brutas:** `fails=[]` · `makefile_checked=True`

#### `C0.13` — Cppcheck Headless (cppcheck_vsh.xml) (`SKIP` | `1.4 ms`)
- **Camada:** Pre-Build | L2/L3 AST Opcional | **Regras:** `BP-O3-01, BP-O2-01, BP-O3-08` | **Gravidade de Falha:** `S3->S4`
- **O que verifica:** Analise estatica interprocedural com regras XML VSH (ativa quando cppcheck esta no PATH).
- **Falha no console prevenida:** Ponteiros nulos, vazamentos e violacoes VSH em cadeias longas.
- **Resultado obtido:** `cppcheck nao instalado no PATH (opcional; regras prontas em cppcheck_vsh.xml)`

#### `C0.8` — Harness C Real de Sistema (UBSan + 2000 Chaos) (`PASS` | `842.3 ms`)
- **Camada:** Pre-Build | Simulacao Dinamica C | **Regras:** `BP-O2-04, BP-O3-02, BP-O3-06` | **Gravidade de Falha:** `S4`
- **O que verifica:** Execucao das funcoes reais de fanlite.h com UBSan (S01..S03 + 2000 passos chaos).
- **Falha no console prevenida:** Undefined Behavior, underflow de mutex e corrupcao de estado/log.
- **Resultado obtido:** `C08_SYS_HARNESS_OK|S01..S03=PASS|chaos=2000|mtx_locks=337|depth=0|underflow=0|san=UBSan`
- **Metricas brutas:** `pass=True` · `output=C08_SYS_HARNESS_OK|S01..S03=PASS|chaos=2000|mtx_locks=337|depth=0|underflow=0|san=UBSan` · `error=`

#### `C0.9` — Teste de Mutacao de Sistema (6 Mutantes) (`PASS` | `3358.0 ms`)
- **Camada:** Pre-Build | Prova de Eficacia | **Regras:** `BP-O2-04, GOV-022` | **Gravidade de Falha:** `S4`
- **O que verifica:** Injecao de 6 defeitos reais em fanlite.h exigindo 100% de deteccao pela C0.8.
- **Falha no console prevenida:** Falsa sensacao de seguranca por suite permissiva.
- **Resultado obtido:** `Mutacao de sistema: 6/6 mortos (100.0%) em 3.36s`
- **Metricas brutas:** `total=6` · `mortos=6` · `sobreviventes=[]` · `score_pct=100.0` · `duracao_s=3.36`

#### `C0.7` — Auditoria Binaria & Disassembly PPC64 (.sprx) (`PASS` | `32.0 ms`)
- **Camada:** Pos-Build | L5 Binario FSELF/PRX | **Regras:** `BP-O1-02, BP-O1-04, BP-O1-10` | **Gravidade de Falha:** `S4->S5`
- **O que verifica:** PT_LOAD <= 1024 KB, 15 imports VSH, balanco real de bl mutex e 1 site sb_0x14 guardado.
- **Falha no console prevenida:** Carga de .sprx invalido, bootloop ou leitura SB sem guarda.
- **Resultado obtido:** `SPRX=962720B PT_LOAD=839.9KB | imports=15 VSH OK | mtx bl=10/10 | sb_0x14=1(guardado) | sha=431033068b2a...`
- **Metricas brutas:** `sprx_path=webftp_server_strip.sprx` · `sprx_file_bytes=962720` · `sprx_sha256=431033068b2ab27194c0c6bc60a90d412835ce46a31ba9ba44f8f510e950d771` · `is_fself=True` · `sym_present=True` · `memsz_bytes=860016` · `imports=[15 itens]` · `forbidden_imports=[]` · `sc_counts={'100': 1, '101': 1, '102': 1, '104': 1}` · `mtx_lock_fn=0x31878`

#### `C0.14` — Secoes ELF (.sym / ppu-lv2-size) & Simbolos UND (`PASS` | `1.8 ms`)
- **Camada:** Pos-Build | L5 Linker & Secoes | **Regras:** `BP-O1-04, BP-O1-10, BP-O2-07` | **Gravidade de Falha:** `S4->S5`
- **O que verifica:** Mapa .text/.rodata/.data/.bss, .eh_frame = 0 B e zero UND de bibliotecas de jogo.
- **Falha no console prevenida:** Inflamento de .bss/.data, .eh_frame em VSH e simbolos de GameOS.
- **Resultado obtido:** `size: .text=656.5KB .rodata=123.7KB .data=25.3KB .bss=34.3KB (total=839.8KB/1024KB) | .eh_frame=0B | UND forte=11 weak=0`
- **Metricas brutas:** `text_bytes=672260` · `rodata_bytes=126656` · `data_bytes=25948` · `bss_bytes=35084` · `total_alloc_bytes=859948` · `eh_frame_bytes=0` · `und_strong=[11 itens]` · `und_weak=[]`

---

## Etapa 1 — Scan de Engines & Compilacao (`_1-Make_DTOOLS-ENGINES.bat`)

- **Engines validados:** `4` | **Emergencias externas:** `0` (fallback base 65,1% + corte ativo) | **Helpers:** `dfan_p8_base.h`
- **Defaults `@DEF`:** `modo=3 eng=PID piso=m1/25.5% av=1 ps2=m0/28.6% clk=0 emg=PID(80/83C,T=0,A=1,S=1)` *(com `gravar_logs=0` por padrao)*
- **Recursos embutidos:** Clocks `23 (AUTOFAN_CLOCKS.txt | sha=EE8A8A35)` | VshFpsCounter `31 linhas (VshFpsCounter.yaml | sha=3D780003)`
- *Nota (Modo Publico): parametros numericos `@P8` e caminhos locais omitidos.*

## Etapa 2 — Pos-Build 1-Click: Camada 1 (SYM/SPRX), Strip Seguro & Motores P8 (`_2-Pos_Build_DTOOLS.bat`)

- **Camada 1 (`.sym`):** `20/20 vitais presentes (total funcs=1214)` | **Pilhas:** `poll=7376 B / 49152 B | www=25968 B / 65536 B | max_engine=496 B` | **Imports:** `15 libs VSH validas (0 proibidas)` | **Recursos `.rodata`:** `4/4 marcadores presentes em .rodata`
- **Strip & Assinatura FSELF:** `-` | **Relocacoes `PT_SCE_PPURELA`:** `136080 B` (integras pos-strip)
- **Suite P8 Motores (`test_p8_motores.py`):** `14/14 APROVADOS (-std=c89 e -std=gnu99, -Wall -Wextra -Werror -Wstack-usage=4096)`

## Etapa 3 — Validacao VLAB: Binario Camada 5 + Runner RPCS3 (`Dtools_Code.py`)

- **[4A] Auditoria Binaria (`perfil=vsh`):** `FSELF 0x8000 desencapsulado (3 segs, 0 zlib, ELF 961312 B)`
  - **Camada 5:** `G5.1=PASS | G5.2=PASS | G5.3=PASS | G5.4=PASS | G5.5=PASS | G5.6=PASS | G5.7=PASS`
  - **Memoria & Pilha:** `839.86 KB / 1024 KB (14 pags 64KB = 896 KB Lv-2) | pilha max_frame=25968 B, pior_cadeia=50816 B`
  - **Imports VSH (15):** `allocator, cellRtc, netctl_main, paf, stdc, sysPrxForUser, sys_fs, sys_io, sys_net, vsh, vshcommon, vshmain, vshnet, vshtask, xsetting`
  - **Syscalls LV2:** `408 instrucoes (62 distintas, 21 nao resolvidas)`
- **[4B] Runner RPCS3 (`LOAD 480 + START_PREPARE 481`):** `OS_DOIS_APROVADOS: LOAD/PREPARE aprovado nos dois ambientes`
  - **`COM_FIRMWARE` (FW 4.93, `liblv2` HLE):** `APROVADO_LOAD_PREPARE_LIMITADO (retorno 0, fatais 0)`
  - **`SEM_FIRMWARE` (HLE completo):** `APROVADO_LOAD_PREPARE_LIMITADO (retorno 0, fatais 0)`
  - *Ruido conhecido do runtime PSL1GHT do host apos PASS (2 linhas `unmap EINVAL / free ESRCH`): nao pertence ao `.sprx`.*

## Etapa 4 — Auditoria de Contratos, Anti-Heuristica & Alta Hardness (`_3-Auditoria_Contratos_DTOOLS.bat`)

- **Selo Contraprova:** `APROVADO` | **Duracao:** `34.48s` | **Achados por Gravidade:** `0`
- **Etapa 4.1 — Classe P (Oraculo de Contratos, UI Unica & Resgate PID):** `0 lacunas`
- **Etapa 4.2 — Contratos Reais C (UBSan) & Motores P8:** `CONTRATOS_REAIS_C_UBSAN_OK (ABI+UIUnica+ResgatePID+Teto72C+NoDeadlock+83C+Sensor+Topo2ln)` + `test_p8_motores.py --no-asan: PASS`
- **Etapa 4.3 — Alta Hardness & Mutacao (Estagio 3):** `test_p8_alto_esforco.py --estagio 3 --no-asan: PASS` (`-Wstack-usage=1024` no harness x64)

## Etapa 5 — Camada 4: PBT Multi-Planta + Stateful Chaos + Falsificacao (`_4-Engine_PBT_DTOOLS.bat`)

- **Selo Camada 4:** `PENDENTE` (`-` | **Zero falhas Classe A**)
- **Suite 1 (PBT Multi-Planta Controlavel):** `-`
- **Suite 2 (Resgate Termico Direto -> PID):** `-`
- **Suite 3 (Propriedades Metamorficas):** `-`
- **Suite 4 (Stateful Chaos):** `-`
- **Suite 5 (Falsificacao Adversarial):** `-`

## Etapa 6 — Correcoes Auditadas & Gate Final de Hardware (Fase D — `CECHA00`)

- **Correcoes ativas neste build (`CAMADA0_LOG_CORRECOES.md`):**
  - `C0-CORR-001` (`C0.10` / `BP-O2-03` / `S2->S5`): `SYS_SYNC_PRIORITY_INHERIT` (BPIP) em `main.c:L46` (`afl_mtx_init`).
  - `C0-CORR-002` (`C0.11` / `L3` / `S3->S4`): 23 chamadas `sprintf()` substituidas por `snprintf()` limitado em `include/poll/fanlite.h`.
- **Pendencia para promocao `C4 -> C5` (Fase D na `CECHA00 / COK-001`, `CFW Evilnat 4.93`):**
  - Lembrar de ligar temporariamente **`gravar_logs = 1`** na UI `/setup.ps3` apenas para a sessao de coleta `D1..D5` (boot frio XMB 10 min, estresse HTTP+disco, `XMB -> Jogo PS3 -> XMB`, modo PS2, unload limpo) e desligar novamente (`gravar_logs = 0`) para uso diario.