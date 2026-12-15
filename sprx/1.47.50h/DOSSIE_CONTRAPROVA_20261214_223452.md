# Dossie da Contraprova - 20261214_223452

- **Selo:** `APROVADO`
- **Duracao:** `35.52s`
- **SPRX SHA-256:** `D805B2D468F588222B260AA8A2F9D9BEA432005092AF44447E9E6346D067B11C`

## Achados por Gravidade: 0

## Etapa 1 - Classe P (Oraculo): 0 lacuna(s)

## Etapa 2 - Contratos C (UBSan) & Motores P8: 0 erro(s)
- CONTRATOS_REAIS_C_UBSAN_OK (ABI+UIUnica+ResgatePID+Teto72C+NoDeadlock+83C+Sensor+Topo2ln)
- test_p8_motores.py --no-asan: PASS

## Etapa 3 - Alta Hardness: 0 erro(s)
- Etapa 3 reexecutada com -Wstack-usage=1024 no harness x64 (shadow space Windows; build/wm intocado).
- test_p8_alto_esforco.py --estagio 3 --no-asan: PASS


PS E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA> E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\_0-CAMADA_ZERO.bat
[PASS] C0.1: Estrutura .bss enxuta (slots=8, ring=16x80B, v3_campo=24B, diag~2560B)
[PASS] C0.2: Maior frame de pilha medido=0B (limite=4096B)
[PASS] C0.3: Guarda BUFFER_SIZE em runtime ativa e UI /setup.ps3 enxuta
[PASS] C0.4: Scratch unico afl_io_scratch[4096] consolidado (alvo estatico <= 68 KB)
[PASS] C0.5: Mutex balanceado por funcao e zero erros de snprintf em fanlite.h/setup.h
[PASS] C0.6: Zero afl_ram_permite, toggle_fps/combos nativos (sleep 3s), zero VshFpsCounter.yaml, SB 0x14 blindada (~12s/pos-15s/3-err), LV1 blindado
[PASS] C0.10: Zero Bug #47766, zero heap/RSX/SPU no nucleo, BPIP OK (regras=regras_camada0.json)
[PASS] C0.11: CFG/Dados limpos no nucleo DTOOLS (0 loops sem yield, 0 strcpy/sprintf/gets)
[PASS] C0.12: Arquitetura Cell/PPC64 limpa (0 casts desalinhados FP/u64, 0 flags PRX proibidas)
[SKIP] C0.13: cppcheck nao instalado no PATH (opcional; regras prontas em cppcheck_vsh.xml)
[PASS] C0.8: C08_SYS_HARNESS_OK|S01..S03=PASS|chaos=2000|mtx_locks=337|depth=0|underflow=0|san=UBSan
[PASS] C0.9: Mutacao de sistema: 6/6 mortos (100.0%) em 3.42s
[PASS] C0.7: SPRX=962720B PT_LOAD=839.9KB | imports=15 VSH OK | mtx bl=10/10 | sb_0x14=1(guardado) | sha=d805b2d468f5...
[PASS] C0.14: size: .text=656.5KB .rodata=123.7KB .data=25.3KB .bss=34.3KB (total=839.8KB/1024KB) | .eh_frame=0B | UND forte=11 weak=0

Resumo Camada Zero (all): 14/14 sem FAIL
Pressione qualquer tecla para continuar. . .


PS E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA> E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\_1-Make_DTOOLS-ENGINES.bat
[1/3] escaneando e validando engines e emergencias em "E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\include\poll\engines"...
=== scan_engines.py (Dtools AutoFan r18) ===
Pasta escaneada : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\include\poll\engines
Engines validos : 4
  [OK] PLI        (pli.h         ) prio=185 flags=DFAN_EF_P8|DFAN_EF_PURGE|DFAN_EF_SB|DFAN_EF_GD_TREND
  [OK] TSM        (tsm.h         ) prio=190 flags=DFAN_EF_P8|DFAN_EF_PURGE|DFAN_EF_SB|DFAN_EF_GD_TREND
  [OK] FLC        (flc.h         ) prio=195 flags=DFAN_EF_P8|DFAN_EF_PURGE|DFAN_EF_SB|DFAN_EF_GD_TREND
  [OK] PID        (pid.h         ) prio=200 flags=DFAN_EF_P8|DFAN_EF_PURGE|DFAN_EF_SB|DFAN_EF_GD_TREND [PADRAO]
Emergencias     : 0
Helpers         : dfan_p8_base.h
Presets embutid.: 2 (AUTOFAN_PRESETS.txt | sha=7B9F59E1)
  [PRESET] P64+6    XMB=66.75 CELL=69.75 RSX=69.75 TOL=2.00 BST=25.1% PG=120/30s
  [PRESET] P66+4    XMB=68.75 CELL=69.75 RSX=69.75 TOL=2.00 BST=25.1% PG=120/30s [PADRAO]
Presets P8 (@P8): 11
  [@P8] PID   Default            p=[400, 28, 18, 220, 100, 25, 75, 5] bias=+0.00C mods=0x7B
  [@P8] PID   Smooth             p=[550, 18, 10, 40, 20, 20, 70, 8] bias=+0.25C mods=0x57
  [@P8] PID   Classic PI         p=[600, 20, 11, 0, 20, 20, 55, 3] bias=+0.25C mods=0x13
  [@P8] PID   PI No SB           p=[600, 20, 11, 0, 20, 20, 55, 3] bias=+0.25C mods=0x03
  [@P8] PID   Pure P             p=[800, 0, 0, 0, 20, 0, 60, 4] bias=+0.25C mods=0x21
  [@P8] PLI   Default            p=[400, 225, 450, 22, 29, 42, 62, 10] bias=+0.00C mods=0x0F
  [@P8] PLI   Quiet              p=[450, 250, 500, 21, 27, 36, 56, 12] bias=+0.00C mods=0x0F
  [@P8] TSM   Default            p=[125, 75, 2, 1, 4, 10, 200, 5] bias=-0.25C mods=0x1B
  [@P8] TSM   Wide Cruise        p=[150, 100, 2, 1, 5, 14, 250, 4] bias=-0.25C mods=0x1B
  [@P8] FLC   Default            p=[250, 300, 120, 40, 45, 12, 75, 20] bias=+0.00C mods=0x1F
  [@P8] FLC   Firm               p=[200, 250, 150, 35, 35, 10, 65, 25] bias=+0.00C mods=0x1F
Defaults @DEF   : modo=3 eng=PID piso=m1/25.5% av=1 ps2=m0/27.5% clk=0 emg=PID(80/83C,T=0,A=1,S=1)
Clocks embutidos: 23 (AUTOFAN_CLOCKS.txt | sha=EE8A8A35)
VshFpsCounter   : 31 linhas (VshFpsCounter.yaml | sha=3D780003)
AFL_BUILD_SHA   : DB0A2D81FA8C
TREE_SHA256     : b729e92febfc4b9d22e3205efa89621e209b0a333f4de5615ed863a89ce017d8
AVISO: 0 engines de emergencia em "E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\include\poll\engines" - usando fallback base (rampa 65.1% + corte).
[2/3] preparando build limpo em "E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm"...
[3/3] compilando webftp_server.sprx...

================ PRONTO ================
E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\sprx_FULL\webftp_server_full.sprx
Copie para /dev_hdd0/plugins/webftp_server.sprx no PS3 e reinicie.
Log completo: E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\dfan_r18_2026-12-14_22-34-07.log

Pressione qualquer tecla para continuar. . .
PS E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA> E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\_2-Pos_Build_DTOOLS.bat

============================================================================
 ps3-DTOOLS Pos-Build 1-Click v2.4   [Modo: tudo]
 COMPILA : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA
 VLAB    : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS_VLAB\Dtools_Code.py
============================================================================

[1/4] Auditoria Camada 1 no webftp_server.sym (simbolos, pilhas PPU e imports VSH)...
=== Auditoria Camada 1 (SYM) ===
Arquivo : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\webftp_server.sym (3813176 B / 3723.8 KB)
SHA-256 : c9fd874d4c3bed1023eb20a785b8857e536329ae7f32a85806846c1a0deb2949
PT_LOAD : filesz=824932 B (805.6 KB) | memsz=860016 B (839.9 KB) | reloc=136080 B
Simbolos: 20/20 vitais presentes (total funcs=1214)
Pilhas  : poll=7376 B / 49152 B | www=25968 B / 65536 B | max_engine=496 B
Imports : 15 libs VSH validas (0 proibidas)
Recursos: 4/4 marcadores presentes em .rodata
AUDIT_MEMSZ=860016
AUDIT_RELSZ=136080
RESULTADO: APROVADO

[2/4] Aplicando strip seguro no PRX (preservando .sym) e assinando FSELF...
  - Tentando ppu-lv2-prx-strip (--strip-debug --strip-section-header)...
  [OK] Strip aplicado com: ppu-lv2-prx-strip (--strip-debug --strip-section-header)
=== Auditoria Camada 1 (SPRX) ===
Arquivo : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\webftp_server_strip.sprx (962720 B / 940.2 KB)
SHA-256 : d805b2d468f588222b260aa8a2f9d9bea432005092af44447e9e6346d067b11c
PT_LOAD : filesz=824932 B (805.6 KB) | memsz=860016 B (839.9 KB) | reloc=136080 B
Pos-strip: PT_LOAD[0] + relocacoes PRX integros, 0 imports proibidos
AUDIT_MEMSZ=860016
AUDIT_RELSZ=136080
RESULTADO: APROVADO

[3/4] Rodando testes locais em REVISAO\ferramentas...
Engines validos : 4
Emergencias     : 0
AFL_BUILD_SHA   : DB0A2D81FA8C
  - Executando _0-CAMADA_ZERO (test_camada0_hw.py)...
[PASS] C0.1: Estrutura .bss enxuta (slots=8, ring=16x80B, v3_campo=24B, diag~2560B)
[PASS] C0.2: Maior frame de pilha medido=0B (limite=4096B)
[PASS] C0.3: Guarda BUFFER_SIZE em runtime ativa e UI /setup.ps3 enxuta
[PASS] C0.4: Scratch unico afl_io_scratch[4096] consolidado (alvo estatico <= 68 KB)
[PASS] C0.5: Mutex balanceado por funcao e zero erros de snprintf em fanlite.h/setup.h
[PASS] C0.6: Zero afl_ram_permite, toggle_fps/combos nativos (sleep 3s), zero VshFpsCounter.yaml, SB 0x14 blindada (~12s/pos-15s/3-err), LV1 blindado
[PASS] C0.8: C08_SYS_HARNESS_OK|S01..S03=PASS|chaos=2000|mtx_locks=337|depth=0|underflow=0|san=UBSan
[PASS] C0.9: Mutacao de sistema: 6/6 mortos (100.0%) em 3.21s
[PASS] C0.7: SPRX=962720B PT_LOAD=839.9KB | imports=15 VSH OK | mtx bl=10/10 | sb_0x14=1(guardado) | sha=d805b2d468f5...

Resumo Camada Zero (all): 9/9 sem FAIL
  - Executando test_p8_motores.py (14 baterias C89/gnu99 + pilha)...
[OK] Compilacao -std=c89 -O2 -Wall -Wextra -Werror -Wstack-usage=4096
[OK] Compilacao -std=gnu99 -O2 -Wall -Wextra -Werror -Wstack-usage=4096
=== TODOS OS 14 TESTES P8 APROVADOS (0 FALHAS) ===

[4/4] Validacao VLAB (Dtools_Code.py)...
  - [4A] Dtools_Code.py binario --perfil vsh "E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\webftp_server_strip.sprx"
== webftp_server_strip.sprx: APROVADO_BINARIO_VSH (perfil=vsh)
   FSELF 0x8000 desencapsulado (3 segs, 0 zlib, ELF 961312 B)
   imports (15): allocator, cellRtc, netctl_main, paf, stdc, sysPrxForUser, sys_fs, sys_io, sys_net, vsh, vshcommon, vshmain, vshnet, vshtask, xsetting
   syscalls: 408 instrucoes (62 distintas, 21 nao resolvidas)
   Camada 5: G5.1=PASS | G5.2=PASS | G5.3=PASS | G5.4=PASS | G5.5=PASS | G5.6=PASS | G5.7=PASS
   PT_LOAD : 839.86 KB / 1024 KB (14 pags 64KB = 896 KB Lv-2) | pilha max_frame=25968 B, pior_cadeia=50816 B
Laudo binario: E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS_VLAB\BINARIO\BINARIO_20261214_2234

  - [4B] Dtools_Code.py runner --alvo "E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\webftp_server_strip.sprx" --modo ambos --perfil vsh --liblv2 hle
         Aguarde: executando RPCS3 (LOAD 480 + START_PREPARE 481)...
RPCS3: SYS: LLVM version: 22.1.8
RPCS3: SYS: Firmware version: 4.93
RPCS3: SYS: LLVM version: 22.1.8
RPCS3: SYS: Missing Firmware
host: identificando ferramentas, headers e bibliotecas do SDK...
host: reaproveitado com identidade de build validada (_runner_host\R07_fc3f35acba564130\vlab_host.elf)
host: imports validados (120 funcoes)
rpcs3_semfw: programa pronto (0 ligados, 0 copiados), sem firmware
COM_FIRMWARE: liblv2 HLE (o RPCS3 inicia o processo; as outras bibliotecas do firmware LLE)
Alvos selecionados: 1; modos: 2. --variante seleciona a pasta; --alvo seleciona um arquivo.
== wm/webftp_server_strip.sprx
COM_FIRMWARE: rodando (rpcs3, perfil=vsh, ate 90 s)...
COM_FIRMWARE: APROVADO_LOAD_PREPARE_LIMITADO (retorno 0, fatais 0)
[RUIDO CONHECIDO | ORIGEM: RUNTIME DO HOST] limpeza do heap do PSL1GHT depois do PASS (2 linhas: unmap EINVAL / free ESRCH). Nao e do DTOOLS e nao muda o veredito; linhas preservadas no RPCS3.log.
      erros registrados pelo RPCS3: 20 (18 nao classificados; ver LAUDO.json)
SEM_FIRMWARE: rodando (rpcs3_semfw, perfil=vsh, ate 90 s)...
[CONTEXTO DTOOLS] Modo SEM_FIRMWARE: firmware ausente por escolha do teste; bibliotecas configuradas em HLE.
[INFO ESPERADA | ORIGEM: RPCS3] 'Missing Firmware' e uma mensagem do emulador: firmware nao instalado. No modo SEM_FIRMWARE, esta ausencia e intencional. Aguarde o veredito DTOOLS.
[INFO ESPERADA | ORIGEM: RPCS3] O emulador informou firmware ausente. Condicao esperada em SEM_FIRMWARE; nao e o veredito do DTOOLS. Resultado abaixo:
SEM_FIRMWARE: APROVADO_LOAD_PREPARE_LIMITADO (retorno 0, fatais 0)
[RUIDO CONHECIDO | ORIGEM: RUNTIME DO HOST] limpeza do heap do PSL1GHT depois do PASS (2 linhas: unmap EINVAL / free ESRCH). Nao e do DTOOLS e nao muda o veredito; linhas preservadas no RPCS3.log.
      erros registrados pelo RPCS3: 12 (10 nao classificados; ver LAUDO.json)
webftp_server_strip.sprx: OS_DOIS_APROVADOS: LOAD/PREPARE aprovado nos dois ambientes
Laudos: E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS_VLAB\RUNNER\RUNNER_20261214_2234

================ POS-BUILD 1-CLICK APROVADO E PUBLICADO ================
  .sym preservado (auditoria) : 3813176 bytes
  .sprx final (stripped)      : 962720 bytes - E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\sprx_FULL\webftp_server_full.sprx
SHA256 hash de E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\sprx_FULL\webftp_server_full.sprx:
d805b2d468f588222b260aa8a2f9d9bea432005092af44447e9e6346d067b11c
CertUtil: -hashfile : comando concluído com êxito.
  Backup anterior salvo em     : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\sprx_FULL\_backup\webftp_server_full_2026-12-14_22-34-24.sprx

Log completo: E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\pos_build_2026-12-14_22-34-24.log
Pressione qualquer tecla para continuar. . .
PS E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA> E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\_3-Auditoria_Contratos_DTOOLS.bat
============================================================================
 ps3-DTOOLS - AUDITORIA DE CONTRATOS, ANTI-HEURISTICA E HARDNESS (3 ETAPAS)
 w64devkit : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\w64devkit\bin
 Build WM  : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm
 Dossie    : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\dossie_20261214_223452
============================================================================
[Etapa 1/3] Classe P (Oraculo de Contratos, UI Unica e Resgate PID)...
  [OK] 0 lacunas Classe P.
[Etapa 2/3] Contratos Reais C (UBSan) & Suite P8 Motores...
  [OK] CONTRATOS_REAIS_C_UBSAN_OK (ABI+UIUnica+ResgatePID+Teto72C+NoDeadlock+83C+Sensor+Topo2ln)
  [OK] test_p8_motores.py --no-asan: PASS
[Etapa 3/3] Alta Hardness & Mutacao...
  [OK] Etapa 3 reexecutada com -Wstack-usage=1024 no harness x64 (shadow space Windows; build/wm intocado).
  [OK] test_p8_alto_esforco.py --estagio 3 --no-asan: PASS

[SELO: APROVADO] Dossie e .sprx promovidos para:
  E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\sprx_FULL\DISPONIVEL_TESTE_REAL

Pressione qualquer tecla para continuar. . .
PS E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA> E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\_4-Engine_PBT_DTOOLS.bat
============================================================================
 ps3-DTOOLS - CAMADA 4 (PARTE 1): PBT + STATEFUL CHAOS + FALSIFICACAO
 w64devkit : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\w64devkit\bin
 Include   : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\include
 Dossie    : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\camada4_20261214_223536
============================================================================
[INFO] Biblioteca 'hypothesis' nao instalada. Rodando no backend nativo deterministico.
       Para shrinking automatico e banco .hypothesis, rode: pip install hypothesis

============================================================================
 ps3-DTOOLS - CAMADA 4 (PARTE 1): PBT + STATEFUL CHAOS + FALSIFICACAO
 Include  : E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build\wm\include
 Backend  : Nativo (PRNG deterministico; instale 'pip install hypothesis' para shrinking automatico)
 Escala   : S1=600 | S4=80 seqs | S5=150 iters/motor
============================================================================
[0/5] Compilando biblioteca nativa C (dfan_kiss.h + PID/PLI/TSM/FLC + UBSan)...
  [OK] Biblioteca nativa compilada e carregada (ZERO e00.h/e10.h).
[1/5] Suite 1: PBT Multi-Planta Controlavel (Oraculo de Viabilidade + Vivacidade)...
  [OK] 600 cenarios (408 controlaveis) | bloqueantes=0
[2/5] Suite 2: Resgate Termico Direto -> PID (80C->PID preset + 81.5C + 83C + 2 sensores)...
  [OK] 304 cenarios | bloqueantes=0
[3/5] Suite 3: Propriedades Metamorficas (T_amb+, pasta degradada, TDP+)...
  [OK] 12 pares | bloqueantes=0
[4/5] Suite 4: Stateful Chaos (M<->S<->A, troca engine, pausa 15s, glitch, sensores)...
  [OK] 80 sequencias / 10422 passos | bloqueantes=0
[5/5] Suite 5: Falsificacao Adversarial (pior overshoot e pior acustico em plantas controlaveis)...
  [OK] Concluida nos 4 engines | bloqueantes=0
    - PID: pior_overshoot=+22.97C (Tmax=94.22C) | pior_acustico=9 rev/60s (76.7 dPWM/min)
    - PLI: pior_overshoot=+15.92C (Tmax=89.67C) | pior_acustico=8 rev/60s (79.0 dPWM/min)
    - TSM: pior_overshoot=+23.69C (Tmax=94.94C) | pior_acustico=9 rev/60s (76.3 dPWM/min)
    - FLC: pior_overshoot=+21.59C (Tmax=92.84C) | pior_acustico=9 rev/60s (78.2 dPWM/min)

Relatorios salvos em:
  E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\camada4_20261214_223536\CAMADA4_ENGINE_PBT_20261214_223536.md
  E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\camada4_20261214_223536\CAMADA4_ENGINE_PBT_20261214_223536.json

[SELO CAMADA 4 ENGINE: APROVADO] (1.22s | bloqueantes=0)

[SELO CAMADA 4: APROVADO] Zero falhas Classe A. Laudos em:
  E:\EMU\PS3\Auto_fan_ps3-DTOOLS\DTOOLS\LITE\COMPILA\build_logs\camada4_20261214_223536
