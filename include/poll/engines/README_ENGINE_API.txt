===============================================================================
Dtools AutoFan r18 - Contrato Dinamico de Engines (poll/engines/*.h)
===============================================================================

Esta pasta e lida DINAMICAMENTE em tempo de preparacao de build pelo script:

    python3 scan_engines.py

Nenhum nome de engine e fixado no codigo-fonte base. Qualquer arquivo .h
colocado em poll/engines/ e inspecionado, validado (metadados + dependencias +
assinatura C em gcc) e integrado automaticamente em:
  - poll/dfan_engines_gen.h  (includes, tabela de descritores, SHA-256)
  - /setup.ps3              (dropdown AutoFan, Boost e Purge por capacidade)
  - /cpursx.ps3             (CENA + Fator Termico + Guarda)
  - LOG_TEMP.txt            (cabecalho + # ENGINE TROCADO)
  - AUTOFAN_ALVOS.txt       (engine_nome=<NOME>)

-------------------------------------------------------------------------------
1. CABECALHO OBRIGATORIO EM CADA ENGINE (.h)
-------------------------------------------------------------------------------
Inclua este bloco de metadados no topo do arquivo .h do engine:

/*
 * @DFAN_ENGINE_API      1
 * @DFAN_ENGINE_NAME     K10
 * @DFAN_ENGINE_DESC     Descricao curta do engine
 * @DFAN_ENGINE_STEP     dfan_k10_passo
 * @DFAN_ENGINE_FLAGS    DFAN_EF_SB
 * @DFAN_ENGINE_PRIO     100
 * @DFAN_ENGINE_REQUIRES
 */

Campos:
  @DFAN_ENGINE_API      : obrigatorio, deve ser 1
  @DFAN_ENGINE_NAME     : obrigatorio, 1..15 chars [A-Za-z0-9_-], unico na pasta
  @DFAN_ENGINE_DESC     : opcional, descricao curta (ate 63 chars)
  @DFAN_ENGINE_STEP     : obrigatorio (exceto engine com DFAN_EF_V515: usar NONE)
  @DFAN_ENGINE_FLAGS    : combinacao com '|' de:
                           0                (nenhuma)
                           DFAN_EF_PURGE    (habilita Purge + timeouts [s] na UI)
                           DFAN_EF_BOOST    (habilita slider/campo Boost na UI)
                           DFAN_EF_GD_TREND (usa tendencia do Guarda na emergencia)
                           DFAN_EF_V515     (usa engine analitico dfancontrol.h)
                           DFAN_EF_SB       (usa leitura da Southbridge)
  @DFAN_ENGINE_PRIO     : inteiro (maior = selecionado como padrao; ordem na UI)
  @DFAN_ENGINE_REQUIRES : opcional, lista separada por virgula de arquivos
                         necessarios em poll/engines/ (ex.: k10.h ou dfancontrol.h)

Arquivos auxiliares (ex.: dfancontrol.h) que NAO sao engines propriamente ditos
devem conter /* @DFAN_ENGINE_HELPER */ no topo (ou serao ignorados como helper
quando referenciados via @DFAN_ENGINE_REQUIRES por um engine valido).

-------------------------------------------------------------------------------
2. ASSINATURA C OBRIGATORIA (para engines padrao, sem DFAN_EF_V515)
-------------------------------------------------------------------------------
static int <DFAN_ENGINE_STEP>(dfan_kiss_st_t *st,
                             dfan_purge_st_t *pg,
                             const sdut_tabela_t *dut,  /* dut_tabela_t tambem e aceito via alias */
                             const dfan_step_in_t *in,
                             int *fez_reset_o)

Validado automaticamente pelo scan_engines.py com gcc (-std=c89 -Wall -Wextra
-Werror) atribuindo <DFAN_ENGINE_STEP> a dfan_step_fn_t.

-------------------------------------------------------------------------------
3. FLUXO DE USO ANTES DE COMPILAR O .sprx
-------------------------------------------------------------------------------
  1) Copie os .h dos engines desejados para poll/engines/
  2) Rode:   python3 scan_engines.py
             (opcional: --strict para falhar se houver arquivo incompativel)
  3) Compile normalmente com make / PS3 SDK.
===============================================================================

-------------------------------------------------------------------------------
4. EMBUTIR PRESETS NA COMPILACAO (OPCIONAL)
-------------------------------------------------------------------------------
Se houver um arquivo AUTOFAN_PRESETS.txt dentro de poll/engines/, o script
scan_engines.py le o arquivo automaticamente, gera poll/dfan_presets_gen.h e
compila esses presets direto no webftp_server.sprx (substituindo os 2 presets
de fabrica na 1a execucao e preservando edicoes futuras feitas em /setup.ps3).

-------------------------------------------------------------------------------
5. FAMILIA UNIFICADA P8 (DFAN_EF_P8: PID, PLI, TSM, FLC)
-------------------------------------------------------------------------------
Engines com flag DFAN_EF_P8 expoem a interface unificada de 8 parametros,
linha de Modulos (bitmask 1 byte), checkbox unico Trava e Ajuste de Alvo:

  @DFAN_ENGINE_FLAGS    DFAN_EF_P8 | DFAN_EF_PURGE | DFAN_EF_SB | DFAN_EF_GD_TREND
  @DFAN_ENGINE_REQUIRES dfan_p8_base.h
  @DFAN_ENGINE_P8_META  dfan_<nome>_p8_meta
  @DFAN_ALVO_BIAS       0.00   /* opcional, -4.00 .. +4.00 C */

O simbolo declarado em @DFAN_ENGINE_P8_META deve ser uma variavel
`static const dfan_p8_meta_t` validada automaticamente pelo scan_engines.py
via gcc (-std=c89 e -std=gnu99, -Wall -Wextra -Werror).

Presets P8 opcionais podem ser declarados em poll/engines/AUTOFAN_PRESETS.txt
em linhas de comentario retrocompativeis:
  # @P8 <ENG>;<NOME>;p0,p1,p2,p3,p4,p5,p6,p7;<bias_C>;<mods_hex>
