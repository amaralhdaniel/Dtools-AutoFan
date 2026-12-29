// ============================================================================
// ps3-DTOOLS Lite v5.6 - CONSTANTES DE PADRAO E LIMITES DA FAN
// Edite aqui caso queira mudar os padroes de fabrica antes de compilar.
// Importante: estes padroes so entram em instalacao limpa ou campos ainda
// zerados/fora da faixa; valores salvos em /setup.ps3 sao preservados entre
// reinicios e trocas de webftp_server.sprx.
// ============================================================================
/* Padroes de fabrica em centesimos de °C (ex.: 7025 = 70.25 °C) */
#define AFL_ALVO_CELL_PADRAO_C100	(6925)		/* °C x100: Alvo Cell BE padrao = 69.25 °C (P66+6) */
#define AFL_ALVO_RSX_PADRAO_C100	(7175)		/* °C x100: Alvo RSX padrao     = 71.75 °C (P66+6) */
#define AFL_ALVO_XMB_PADRAO_C100	(6875)		/* °C x100: Alvo XMB padrao     = 68.75 °C (P66+6) */
#define AFL_TOL_PADRAO_C100			(200)		/* °C x100: Tolerancia padrao   =  2.00 °C */
#define AFL_STEP_C100				(25)		/* °C x100: passo de ajuste em ?up/?dn e SELECT+UP/DOWN (0.25 °C) */
#define AFL_STEP_FAST_C100			(100)		/* °C x100: passo rapido com R2 em SELECT+UP/DOWN (1.00 °C) */
#define AFL_ALVOS_ARQ				"/dev_hdd0/plugins/LOG_TEMP/AUTOFAN_ALVOS.txt"
#define AFL_PRESETS_ARQ				"/dev_hdd0/plugins/LOG_TEMP/AUTOFAN_PRESETS.txt"
#define AFL_DIAG_ARQ				"/dev_hdd0/plugins/LOG_TEMP/AUTOFAN_DIAG.txt"
#define AFL_EMG_TETO_PWM			(166)		/* 0xA6 = 65.1%: teto eletrico seguro no Auto e 0-engines */
#define AFL_EMG_RAMPA_STEP			(2)		/* +2 PWM/s na rampa gradual de emergencia */
#define AFL_MAX_PRESETS				(12)

#define MY_TEMP 				(68) /* °C padrao webMAN original */
#define AFL_ALVO_CELL_PADRAO	(AFL_ALVO_CELL_PADRAO_C100 / 100)	/* °C int: 69 */
#define AFL_ALVO_RSX_PADRAO		(AFL_ALVO_RSX_PADRAO_C100  / 100)	/* °C int: 71 */
#define AFL_ALVO_XMB_PADRAO		(AFL_ALVO_XMB_PADRAO_C100  / 100)	/* °C int: 68 */
#define AFL_TOL_PADRAO			(AFL_TOL_PADRAO_C100       / 100)	/* °C int: 2  */

#define AFL_GPU_XMB_PADRAO		(400)		/* MHz: GPU (XMB) padrao na instalacao (multiplo de 50) */
#define AFL_VRAM_XMB_PADRAO		(500)		/* MHz: VRAM (XMB) padrao na instalacao (multiplo de 25) */
#define AFL_GPU_JOGO_PADRAO		(450)		/* MHz: GPU (in-game) padrao na instalacao (multiplo de 50) */
#define AFL_VRAM_JOGO_PADRAO	(700)		/* MHz: VRAM (in-game) padrao na instalacao (multiplo de 25) */

#define DEFAULT_MIN_FANSPEED	(25)
#define DEFAULT_MAX_FANSPEED	(80)
#define AFL_DEFAULT_MIN_FAN		(20)
#define AFL_DEFAULT_MAX_FAN		(100)

#define AFL_ALVO_MIN			(50)		/* °C: limite minimo aceito em Alvo Cell BE / RSX / XMB */
#define AFL_ALVO_MAX			(72)		/* °C: teto global seguro (folga >= 8C p/ resgate 80C) */
#define AFL_TOL_MIN				(1)			/* °C: limite minimo da Tolerancia */
#define AFL_TOL_MAX				(4)			/* °C: limite maximo da Tolerancia */
#define AFL_ALVO_MIN_C100		(AFL_ALVO_MIN * 100)	/* 5000 = 50.00 °C */
#define AFL_ALVO_MAX_C100		(AFL_ALVO_MAX * 100)	/* 7200 = 72.00 °C */
#define AFL_TOL_MIN_C100		(AFL_TOL_MIN  * 100)	/*  100 =  1.00 °C */
#define AFL_TOL_MAX_C100		(AFL_TOL_MAX  * 100)	/*  400 =  4.00 °C */
#define AFL_FANMAX_MIN			(50)		/* %: Fan max abaixo de 50% vira 50% */
#define AFL_TAVISO				(80)		/* °C: patamar webMAN (liga log silencioso + Auto se Manual/SYSCON) */
#define AFL_TEMERG_C100			(8150)		/* °C x100: 81.50 °C -> pre-corte 100% fan + balao + CENA: EMERGENCIA */
#define AFL_TDESL				(83)		/* °C: desligamento de seguranca (so acima da faixa + tendencia sem controle) */
#define AFL_MARCA				(0x56)		/* assinatura wm_config->fa2_lite (NAO mudar ao trocar .sprx) */

#define MIN_FANSPEED			(20)				/* %: piso fisico absoluto (20% = 0x33) */
#define MIN_FANSPEED_8BIT		(0x33)				/* 0x33 = 51/255 (20.00%) em 8 bits */
#define MAX_FANSPEED_8BIT		(0xF4)
#define AFL_MAX_FANSPEED_8BIT	(0xFF)
#define MAX_TEMPERATURE			(85)

#define FAN_AUTO 				(0)	/* webman_config->man_speed: 0 = FAN_AUTO, > 0 = manual speed */
#define FAN_MANUAL				(0)	/* webman_config->dyn_temp = max_temp: 0 = FAN_MANUAL, > 0 = target temp */

#define FAN_AUTO2				(2)

#define PERCENT_TO_8BIT(val)	(u8)(((int)(val) * 255) / 100)
#define PERCENT_TO_8BIT_UP(val)	(u8)((((int)(val) * 255) + 99) / 100) /* ps3-DTOOLS: arredonda para cima (65% = 166 = 65% na tela e no VshFpsCounter) */

/* enable_fan_control */
#define DISABLED		(0)
#define ENABLED			(1)
#define TOGGLE_MODE		(2)
#define ENABLE_SC8		(3)
#define PS2_MODE_OFF	(4)
#define ENABLE_AUTO2	(5)

#define SET_PS2_MODE	(0)
#define SYSCON_MODE		(1)
#define MANUAL_MODE		(2)

static u8 fan_speed = MIN_FANSPEED_8BIT; // 0x33
static u8 old_fan   = MIN_FANSPEED_8BIT; // 0x33
static u8 min_fan_speed = MIN_FANSPEED_8BIT; // 0x33
static u8 max_fan_speed = MAX_FANSPEED_8BIT; // 0xF4
static u8 fan_step_size = 0x05;
static u8  max_temp       = 0; // target temperature (0 = FAN_MANUAL/syscon)
static u8  max_temp_eff   = 0; // ps3-DTOOLS: alvo vigente inteiro (compatibilidade)
static u16 max_temp_eff_c100     = 0; // ps3-DTOOLS: alvo CELL/XMB vigente em centesimos de °C (P1/P2/Deriva/M1/M2)
static u16 max_temp_rsx_eff_c100 = 0; // ps3-DTOOLS: alvo RSX vigente em centesimos de °C (P1/P2/Deriva/M1/M2)
static u8  max_temp_modo  = 0; // ps3-DTOOLS: regime vigente do DFan (0 = XMB, 1 = M1, 2 = M2)

/* Alvos em centesimos de °C (2 casas decimais, sincronizados com wm_config + AUTOFAN_ALVOS.txt) */
static u16 afl_cell_c100  = AFL_ALVO_CELL_PADRAO_C100;
static u16 afl_rsx_c100   = AFL_ALVO_RSX_PADRAO_C100;
static u16 afl_xmb_c100   = AFL_ALVO_XMB_PADRAO_C100;
static u16 afl_tol_c100   = AFL_TOL_PADRAO_C100;

/* Ponte leve de telemetria da Cena (preenchida em fanlite.h, lida em cpursx.h) */
#define AFL_CENA_OUTRO    0
#define AFL_CENA_P1_AQ    1
#define AFL_CENA_P1_SEG   2
#define AFL_CENA_P2_AQ    3
#define AFL_CENA_P2_SEG   4
#define AFL_CENA_DERIVA   5
#define AFL_CENA_M1_GAP   6
#define AFL_CENA_M1_CRUZ  7
#define AFL_CENA_M2       8
#define AFL_CENA_ECO      9
#define AFL_CENA_EMERG    10
#define AFL_CENA_SENSOR   11
#define AFL_CENA_CH_JOVEM 12
#define AFL_CENA_CH_SOAK  13
#define AFL_CENA_BOOST    14
#define AFL_CENA_KISS     15

#include "dfan_build.h"
/* Telas identicas nas 2 versoes (completo V5.1.5 + Kiss e somente Kiss): centro=titulo, direita=subtitulos sem quebra */
#define AFL_UI_TITULO  "<table id=\"ftit\"><tr><td class=\"ftl\"></td><td class=\"ftc\">Dtools AutoFan</td><td class=\"ftr\">&#9835;&#9835; SMOOTH OPERATOR &#9835;&#9835;</td></tr></table>"
#define AFL_UI_SIG     "Daniel Amaral (daniel.amaral5157@gmail.com)"
#define AFL_UI_RODAPE  "Dtools AutoFan v5.1.5 r18 (" AFL_BUILD_SHA ")"

#define AFL_CFG_OWNER_UNSET  (0)
#define AFL_CFG_OWNER_WM     (1)
#define AFL_CFG_OWNER_AF     (2)

static u8   afl_owner       = 1;
static u8   afl_owner_mudou = 0;
static u8   afl_cfg_mudou   = 0; /* pagina salva / transicao de dono: evento CONFIG ALTERADA */
static u8   afl_af_modo     = 3;

static u8 afl_set_owner(u8 novo_owner)
{
	(void)novo_owner;
	afl_owner = 1U;
	afl_owner_mudou = 0;
	(void)afl_owner;
	(void)afl_owner_mudou;
	webman_config->fa2_owner = AFL_CFG_OWNER_AF;
	return 0;
}

typedef struct {
	u8  cena_id;          /* AFL_CENA_* */
	u8  em_jogo;          /* 0 = XMB, 1 = JOGO */
	u8  pre_fase;         /* 0..3 (espelho de afl_df.pre_fase) */
	u8  pwm_ref;          /* Cap / Piso / Base PWM (0..255) */
	s8  rel_usado;        /* passos consumidos acima da base (0..3) */
	u8  rel_max;          /* orcamento de release (3) */
	s8  dir_ativo;        /* -1 descendo, 0 estavel, +1 rampa */
	s16 gap_c100;         /* erro em centesimos (T - alvo, ex.: -575 = -5.75 C) */
	u16 alvo1_c100;       /* alvo CELL vigente (ou XMB/Preload) */
	u16 alvo2_c100;       /* alvo RSX vigente */
	u8  emerg_estagio;    /* 0=normal, 1=caixa-preta silenciosa, 2=alerta visivel (81.5 C / 3x val / sensor) */
	u16 emerg_fator_c100;     /* fator_emergencia x100 (ex.: 59 = 0.59) */
	u16 emerg_fator_min_c100; /* minimo da sessao (Auto fora de Purge, >= 60 s) */
	u16 emerg_fator_max_c100; /* maximo da sessao (Auto fora de Purge, >= 60 s) */
	u16 guarda_resets;        /* resets frescos executados pelo Guarda na sessao */
	u16 guarda_alertas;       /* entradas no Estagio 1 (caixa-preta) na sessao */
	u16 guarda_emerg;         /* entradas no Estagio 2 (alerta/pre-corte/sensor) */
	u8  sensor_falha;         /* bit0 = CELL fora (> carencia), bit1 = RSX fora (> carencia) */
	u8  sb_status;            /* 0 = indisponivel (--), 1 = OK, 2 = ERR */
	u8  purge_ativo;          /* 1 = Manual Temporario (Purge) ativo */
} afl_ui_cena_t;

static afl_ui_cena_t afl_ui_cena = {0, 0, 0, MIN_FANSPEED_8BIT, 0, 3, 0, 0, AFL_ALVO_XMB_PADRAO_C100, AFL_ALVO_XMB_PADRAO_C100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
/* Linha de identificacao de hardware (preenchida 1x no boot em fanlite.h: ex. "CECHA00 - COK-001 (90nm) - RSX (90nm B03)") */
static char afl_hw_linha[64] = "COK-001 (90nm) - RSX";
static char afl_hw_curto[28] = "COK-001";  /* ex.: "CECHA00/COK14" para balao 4 linhas */
static char afl_hw_ui[44]    = "CEL90/RSX - COK001"; /* tag compacta (compatibilidade) */
static char afl_hw_mod[16]   = "PS3";                /* modelo completo (ex.: "CECHA00") para /setup.ps3 e balao */
static char afl_hw_pl[14]    = "COK001";             /* tag da placa/plat.id (ex.: "COK14") para /setup.ps3 */
static char afl_cell_nm[6]   = "90";       /* litografia CELL sem "nm" (ex.: "90", "65", "45") */
static char afl_rsx_nm[6]    = "";         /* litografia RSX para exibicao ("" se LV1 nao validar e sem rsx= manual) */
static u8   afl_rsx_nm_num   = 90;         /* litografia RSX numerica para calculo interno de Boost (override > LV1 > IDPS) */
static char afl_plat_id[12]  = "";         /* Platform ID validado via LV1 plat.id em maiusculo (ex.: "COK14") */
static char afl_rsx_rev[8]   = "";         /* revisao RSX validada via LV1 hvlog (ex.: "B03", "A01") */
static char afl_syscon_linha[32] = "";     /* Linha 2 do balao: arquitetura/chip/rev SYSCON via syscall 387 */
static u8   afl_lv1_ok       = 0;          /* bit0=plat.id validado, bit1=RSX hvlog validado (0 = somente IDPS) */
static u8   afl_limpo_boot   = 0;          /* 1 = instalacao limpa pendente de sincronizar Boost apos DUT/LV1 */
/* Ultima leitura valida da Southbridge (syscall 383 zona 0x14, centesimos de °C; 0 = indisponivel) */
static u16  afl_sb_c100      = 0;
/* Telemetria passiva Fase 3: Soak Base (0..100, -1=indisp.) e Delta bruto reativo em decimos de % */
#define AFL_DELTA_NA         (-32768)
static s16  afl_soak_pct     = -1;
static s16  afl_fan_delta_c10 = AFL_DELTA_NA;
static void afl_fmt_s10(char *out, s16 c10)
{
	const char sg = (c10 < 0) ? '-' : '+';
	int v = (c10 < 0) ? -(int)c10 : (int)c10;
	if(v == 0) sprintf(out, "0.0");
	else sprintf(out, "%c%i.%i", sg, v / 10, v % 10);
}
/* Modo PS2 Hibrido (V11/V14 R7): precisao 0.1% (centesimos c100) alinhada a PWM exato (ex.: 28.2% = 72 PWM) */
#define AFL_PS2_MIN_C100      ((u16)(MIN_FANSPEED) * 100U)  /* piso minimo % x100 (fancontrol.h) */
#define AFL_PS2_MAX_C100      10000U /* 100.0% (255 PWM) */
#define AFL_PS2_MAN_DEF_C100  3500U  /* 35.0% padrao limpo para build 0-engines / Manual */
#define AFL_PS2_WARN_C100     2510U  /* 25.1%: limiar de alerta quando manual < recomendado */
#define AFL_PS2_MODO_AUTO     0U
#define AFL_PS2_MODO_MANUAL   1U
#define AFL_PS2_MODO_SYSCON   2U
static u16  afl_ps2_c100          = 0;
static u16  afl_ps2_auto_ref_c100 = 0;
static u16  afl_ps2_sessao_c100   = 0;
static u16  afl_ps2_aplicado_c100 = 0; /* rotacao real aplicada ao entrar em SET_PS2_MODE (0 = SYSCON) */
static u16  afl_ps2_pasta_c100    = 0; /* margem automatica p/ pasta termica RSX ressecada (0..250 = 0.00..2.50 C) */
static u8   afl_ps2_manual        = 0; /* espelho legado: 1 quando afl_ps2_modo == AFL_PS2_MODO_MANUAL */
static u8   afl_ps2_modo          = 0; /* 0 = Auto (SB), 1 = Manual (livre 16..100%), 2 = SYSCON (tabela interna) */
static u8   afl_boot_frio         = 0; /* 1 = boot frio confirmado (RSX < 52 C nos primeiros 60 s; distingue de warm reboot) */
static volatile u8 afl_clk_manual_cena = 0; /* 1 = usuario ajustou clock via SELECT+L2+setas nesta cena (pausa watchdog ate trocar cena) */
/* Checkbox "Gravar Logs" em /setup.ps3 (1 = padrao; 0 = desliga logs na origem) + override da Emergencia */
static u8   afl_gravar_logs  = 0;
static u8   afl_emerg_log    = 0; /* 1 = qualquer uma das 4 flags de emergencia forcou gravacao de logs */
static u8   afl_emerg_fan100 = 0; /* 1 = pre-corte ativo em rampa gradual ate AFL_EMG_TETO_PWM (65.1% / 0xA6) */
static u8   afl_base_emg_ativo = 0; /* 1 = protecao de emergencia ativa sobre Manual/SYSCON/0-engines */
/* Fase 6: Emergencia modular (E00/E10) + 3 parametros principais + 3 flags de bancada em AUTOFAN_PRESETS.txt */
#define AFL_EMG_TEMP_DEF_C100  8000U /* 80.00 C */
#define AFL_EMG_DESL_DEF_C100  8300U /* 83.00 C */
static u8   afl_emerg_idx         = (u8)DFAN_EMERG_DEFAULT_IDX;
static u16  afl_emerg_temp_c100   = AFL_EMG_TEMP_DEF_C100;
static u16  afl_emerg_desl_c100   = AFL_EMG_DESL_DEF_C100;
static u8   afl_emerg_teste       = 0; /* 0 = producao segura, 1 = modo teste (auto-desarma no proximo boot) */
static u8   afl_emerg_atuar       = 1; /* 1 = atua no PWM do fan, 0 = modo sombra (teto real 80 C inviolavel) */
static u8   afl_emerg_desl_en     = 1; /* 1 = desligamento real, 0 = dry-run simulado (teto real 80 C inviolavel) */
static u8   afl_emerg_boot_desarm = 0; /* 1 = boot detectou emerg_teste=1 e restaurou producao 80/83 C */
static u8   afl_log_ativo(void) { return (afl_gravar_logs || afl_emerg_log) ? 1 : 0; }

/* Modo Boost configuravel em /setup.ps3 (V14 R7, persistido em AUTOFAN_ALVOS.txt; Piso inicio de Jogo desativado) */
#define AFL_BOOST_MAX_ROT_DEF_C100  2750U  /* 27.5% (70 PWM = P_anc-2 na COK-001 @450MHz, Perfil 3 Suave) */
#define AFL_BOOST_MAX_ROT_MIN_C100  ((u16)(MIN_FANSPEED) * 100U)  /* 25.1% (64 PWM minimo aceito no textbox) */
#define AFL_BOOST_MAX_ROT_MAX_C100  8000U  /* 80.0% */

static u16  afl_boost_max_c100   = AFL_BOOST_MAX_ROT_DEF_C100; /* Teto do Modo Boost (%) em centesimos (ex.: 2820 = 28.2%) */
/* Fase 4: Piso Variavel (0=Fixo, 1=SB Puro C2 [padrao], 2=SB+20s C3, 3=Boost) */
#define AFL_PISO_MIN_C100        ((u16)(MIN_FANSPEED) * 100U)  /* piso minimo % x100 (fancontrol.h) */
#define AFL_PISO_MAX_C100        6510U                         /* 65.1% (0xA6 = teto eletrico seguro) */
#define AFL_PISO_DEF_C100        2550U                         /* 25.5% (65 PWM teto do piso variavel) */
#define AFL_PISO_MODO_FIXO       0U
#define AFL_PISO_MODO_SB_C2      1U
#define AFL_PISO_MODO_SB_C3      2U
#define AFL_PISO_MODO_BOOST      3U
static u8   afl_piso_modo        = AFL_PISO_MODO_SB_C2;
static u16  afl_piso_c100        = AFL_PISO_DEF_C100;
static u8   afl_piso_eff_pwm     = MIN_FANSPEED_8BIT;
/* Fase 5: Alvo Variavel (SB) padrao Opcao C (1 = ativo, 0 = fixo; inibido automaticamente no V515) */
static u8   afl_alvo_var         = 1;
static u8   afl_embed_def_aplicar = 0;
/* Preset de UI ativo (1..afl_presets_n, persistido em AUTOFAN_PRESETS.txt) */
static u8   afl_perfil_ui        = 2;
typedef struct {
	char nome[16];     /* ex.: "P60+7", "P65+7" */
	u16  xmb_c100;
	u16  cell_c100;
	u16  rsx_c100;
	u16  tol_c100;
	u16  boost_c100;
	u16  ps2_c100;     /* 0 = auto (SB/alvos) */
	u8   ps2_manual;
	u8   padrao;       /* 1 = preset ativo/padrao em AUTOFAN_PRESETS.txt */
	u16  purge_jogo_s; /* timeout Purge inicio de jogo (0..300 s, 0 = off) */
	u16  purge_xmb_s;  /* timeout Purge XMB (0..300 s, 0 = off) */
} afl_preset_t;
static afl_preset_t afl_presets[AFL_MAX_PRESETS];
static u8           afl_presets_n  = 0;
static u8           afl_presets_ok = 0;
/* Modo Manual precisao 0.1% (centesimos c100: ex. 3060 = 30.6% -> 78 PWM exato, sem offset +1) */
#define AFL_MAN_MIN_C100     ((u16)(MIN_FANSPEED) * 100U)  /* piso minimo % x100 */
#define AFL_MAN_MAX_C100     9500U  /* 95.0% */
#define AFL_MAN_IG_MAX_C100  5000U  /* 50.0% */
static u16  afl_man_c100         = 3500U; /* Manual base (%) em centesimos */
static u16  afl_man_ig_c100      = 0U;    /* Incremento Manual in-game (%) em centesimos */

/* Engine automatico selecionado dinamicamente (indice na tabela gerada por scan_engines.py) */
#define AFL_PURGE_JOGO_DEF_S  120U
#define AFL_PURGE_XMB_DEF_S   30U
#define AFL_PURGE_MAX_S       300U
static u8   afl_engine_idx        = (u8)DFAN_ENG_DEFAULT_IDX;
static char afl_engine_nome[16]   = "";
static u8   afl_modo_kiss        = 1; /* mantido por compatibilidade de persistencia (todos engines usam API v1) */
static u8   afl_kiss_purge       = 1;
static u16  afl_purge_jogo_s     = AFL_PURGE_JOGO_DEF_S;
static u16  afl_purge_xmb_s      = AFL_PURGE_XMB_DEF_S;
static u8   afl_kiss_ativo(void) { return (DFAN_ENG_COUNT > 0) ? 1 : 0; }
static void afl_parse_token_str(const char *buf, const char *key, char *out, int cap)
{
	if(!out || cap < 2) return;
	out[0] = 0;
	if(!buf || !key) return;
	const char *p = strstr(buf, key);
	if(!p) return;
	p += strlen(key);
	int n = 0;
	while(*p && *p != '&' && *p != '\r' && *p != '\n' && *p != ' ' && *p != '\t' && n < cap - 1)
	{
		if((*p >= 'A' && *p <= 'Z') || (*p >= 'a' && *p <= 'z') || (*p >= '0' && *p <= '9') || *p == '_' || *p == '-')
			out[n++] = *p;
		else break;
		p++;
	}
	out[n] = 0;
}

/* Nome canonico do Preset a partir da janela de operacao arredondada: P<ini>+<delta> */
static void afl_preset_calc_nome(char *out, u16 xmb_c100, u16 cell_c100, u16 rsx_c100, int *ini_o, int *delta_o)
{
	int lo = (int)xmb_c100 - 250;
	if((int)cell_c100 < lo) lo = (int)cell_c100;
	if((int)rsx_c100  < lo) lo = (int)rsx_c100;
	int hi = (int)xmb_c100;
	if((int)cell_c100 > hi) hi = (int)cell_c100;
	if((int)rsx_c100  > hi) hi = (int)rsx_c100;
	int ini   = (lo >= 0) ? ((lo + 50) / 100) : -((-lo + 50) / 100);
	int delta = (hi - lo + 50) / 100;
	if(delta < 0) delta = 0;
	if(ini_o)   *ini_o   = ini;
	if(delta_o) *delta_o = delta;
	if(out) sprintf(out, "P%d+%d", ini, delta);
}

/* Formatacao segura em ponto fixo (sem float no sprintf do VSH/webMAN) */
static void afl_fmt_c100(char *out, u32 c100)
{
	sprintf(out, "%u.%02u", (unsigned)(c100 / 100), (unsigned)(c100 % 100));
}

static void afl_fmt_c10(char *out, u32 c100)
{
	u32 c10 = (c100 + 5U) / 10U;
	sprintf(out, "%u.%u", (unsigned)(c10 / 10U), (unsigned)(c10 % 10U));
}

static void afl_fmt_s100(char *out, int c100)
{
	unsigned mag = (c100 < 0) ? (unsigned)(-c100) : (unsigned)c100;
	sprintf(out, "%s%u.%02u", (c100 < 0) ? "-" : "+", (unsigned)(mag / 100), (unsigned)(mag % 100));
}

static void afl_fmt_pct10(char *out, u8 pwm)
{
	u32 p10 = ((u32)pwm * 1000U + 127U) / 255U;
	sprintf(out, "%u.%u", (unsigned)(p10 / 10), (unsigned)(p10 % 10));
}

static u8 afl_pct_c100_to_pwm(u16 c100)
{
	u32 p = ((u32)c100 * 255U + 5000U) / 10000U;
	if(p < MIN_FANSPEED_8BIT) p = MIN_FANSPEED_8BIT;
	if(p > 255U) p = 255U;
	return (u8)p;
}

static u16 afl_pwm_to_c100_1d(u8 pwm)
{
	u32 p10 = ((u32)pwm * 1000U + 127U) / 255U;
	return (u16)(p10 * 10U);
}

/* Parser em ponto fixo (aceita '.' ou ',' ou URL-encoded '%2C'/'%2E') -> centesimos [lo..hi] */
static u16 afl_parse_c100_str(const char *s, u16 lo, u16 hi, u16 defval)
{
	u32 ip = 0, fp = 0;
	int dig = 0, fd = 0;
	if(!s) return defval;
	while(*s == ' ' || *s == '+') s++;
	while(*s >= '0' && *s <= '9') { if(ip < 1000U) ip = ip * 10U + (u32)(*s - '0'); s++; dig++; }
	if(*s == '.' || *s == ',' || (*s == '%' && s[1] == '2' && (s[2] == 'C' || s[2] == 'c' || s[2] == 'E' || s[2] == 'e')))
	{
		s += (*s == '%') ? 3 : 1;
		while(*s >= '0' && *s <= '9')
		{
			if(fd == 0) { fp += (u32)(*s - '0') * 10U; fd = 1; }
			else if(fd == 1) { fp += (u32)(*s - '0'); fd = 2; }
			else if(fd == 2) { if(*s >= '5') fp++; fd = 3; }
			s++; dig++;
		}
	}
	if(!dig) return defval;
	u32 val = ip * 100U + fp;
	if(val < (u32)lo) val = (u32)lo;
	if(val > (u32)hi) val = (u32)hi;
	return (u16)val;
}

static u16 afl_parse_param_c100(const char *param, const char *key, u16 lo, u16 hi, u16 defval)
{
	const char *p = strstr(param, key);
	if(!p) return defval;
	return afl_parse_c100_str(p + strlen(key), lo, hi, defval);
}

/* Parser inteiro sem dependencias de libc (evita _Stoul com -nodefaultlibs e truncamento u8 de get_valuen) */
static u16 afl_parse_u16_str(const char *s, u16 lo, u16 hi, u16 defval)
{
	u32 v = 0;
	int dig = 0;
	if(!s) return defval;
	while(*s == ' ' || *s == '\t' || *s == '+') s++;
	while(*s >= '0' && *s <= '9') { if(v < 65000U) v = v * 10U + (u32)(*s - '0'); s++; dig++; }
	if(!dig) return defval;
	if(v < (u32)lo) v = (u32)lo;
	if(v > (u32)hi) v = (u32)hi;
	return (u16)v;
}

static u16 afl_parse_param_u16(const char *param, const char *key, u16 lo, u16 hi, u16 defval)
{
	const char *p = strstr(param, key);
	if(!p) return defval;
	return afl_parse_u16_str(p + strlen(key), lo, hi, defval);
}

static void afl_trava_alvo_xmb(void)
{
	// ps3-DTOOLS Lite: valida faixa [50..75 C] de Cell BE, RSX e XMB (independentes, sem trava XMB <= Cell) e sincroniza u8 em wm_config
	if(afl_cell_c100 < AFL_ALVO_MIN_C100) afl_cell_c100 = AFL_ALVO_CELL_PADRAO_C100; else if(afl_cell_c100 > AFL_ALVO_MAX_C100) afl_cell_c100 = AFL_ALVO_MAX_C100;
	if(afl_rsx_c100  < AFL_ALVO_MIN_C100) afl_rsx_c100  = AFL_ALVO_RSX_PADRAO_C100;  else if(afl_rsx_c100  > AFL_ALVO_MAX_C100) afl_rsx_c100  = AFL_ALVO_MAX_C100;
	if(afl_xmb_c100  < AFL_ALVO_MIN_C100) afl_xmb_c100  = AFL_ALVO_XMB_PADRAO_C100;  else if(afl_xmb_c100  > AFL_ALVO_MAX_C100) afl_xmb_c100  = AFL_ALVO_MAX_C100;
	if(afl_tol_c100  < AFL_TOL_MIN_C100)  afl_tol_c100  = AFL_TOL_PADRAO_C100;       else if(afl_tol_c100  > AFL_TOL_MAX_C100)  afl_tol_c100  = AFL_TOL_MAX_C100;

	webman_config->dyn_temp = (u8)(afl_cell_c100 / 100);
	webman_config->fa2_rsx  = (u8)(afl_rsx_c100  / 100);
	webman_config->fa2_xmb  = (u8)(afl_xmb_c100  / 100);
	webman_config->fa2_tol  = (u8)(afl_tol_c100  / 100);
}

static void afl_atualiza_max_eff_ui(void)
{
	if(!max_temp) { max_temp_eff = 0; max_temp_eff_c100 = 0; max_temp_rsx_eff_c100 = 0; return; }
	if(afl_kiss_ativo() && afl_ui_cena.cena_id == AFL_CENA_KISS)
	{
		max_temp_eff_c100     = IS_INGAME ? afl_cell_c100 : afl_xmb_c100;
		max_temp_rsx_eff_c100 = IS_INGAME ? afl_rsx_c100  : afl_xmb_c100;
		max_temp_eff          = (u8)((max_temp_eff_c100 + 50) / 100);
		return;
	}
	if(IS_INGAME && max_temp_modo == 2)
	{
		max_temp_eff_c100     = afl_cell_c100;
		max_temp_rsx_eff_c100 = afl_rsx_c100;
	}
	else if(afl_ui_cena.cena_id == AFL_CENA_BOOST)
	{
		max_temp_eff_c100     = afl_xmb_c100;
		max_temp_rsx_eff_c100 = afl_xmb_c100;
	}
	else if(afl_ui_cena.pre_fase == 1 && afl_xmb_c100 > 1000)
	{
		max_temp_eff_c100     = afl_xmb_c100 - 1000;
		max_temp_rsx_eff_c100 = max_temp_eff_c100;
	}
	else if(afl_ui_cena.pre_fase == 2 && afl_xmb_c100 > 500)
	{
		max_temp_eff_c100     = afl_xmb_c100 - 500;
		max_temp_rsx_eff_c100 = max_temp_eff_c100;
	}
	else
	{
		max_temp_eff_c100     = afl_xmb_c100;
		max_temp_rsx_eff_c100 = afl_xmb_c100;
	}
	max_temp_eff = (u8)((max_temp_eff_c100 + 50) / 100);
}

static u16 get_max_temp_eff_c100(void)
{
	if(!max_temp) return 0;
	if((max_temp_eff_c100 >= 3000) && (max_temp_eff_c100 <= AFL_ALVO_MAX_C100))
		return max_temp_eff_c100;
	if(!IS_INGAME && (afl_xmb_c100 >= AFL_ALVO_MIN_C100) && (afl_xmb_c100 <= AFL_ALVO_MAX_C100))
		return afl_xmb_c100;
	if((afl_cell_c100 >= AFL_ALVO_MIN_C100) && (afl_cell_c100 <= AFL_ALVO_MAX_C100))
		return afl_cell_c100;
	return (u16)max_temp * 100U;
}

static u16 get_max_temp_rsx_eff_c100(void)
{
	if(!max_temp) return 0;
	if((max_temp_rsx_eff_c100 >= 3000) && (max_temp_rsx_eff_c100 <= AFL_ALVO_MAX_C100))
		return max_temp_rsx_eff_c100;
	if(!IS_INGAME && (afl_xmb_c100 >= AFL_ALVO_MIN_C100) && (afl_xmb_c100 <= AFL_ALVO_MAX_C100))
		return afl_xmb_c100;
	if((afl_rsx_c100 >= AFL_ALVO_MIN_C100) && (afl_rsx_c100 <= AFL_ALVO_MAX_C100))
		return afl_rsx_c100;
	return get_max_temp_eff_c100();
}

static u8 get_max_temp_eff(void)
{
	u16 c100 = get_max_temp_eff_c100();
	return (u8)((c100 + 50U) / 100U);
}

#define SC_SET_FAN_POLICY		(389)
#define SC_GET_FAN_POLICY		(409)
#define SC_GET_TEMPERATURE		(383)

u64 get_fan_policy_offset  = 0;
u64 set_fan_policy_offset  = 0;
u64 restore_set_fan_policy = 0; // set in firmware.h

static bool ps2_classic_mounted = false;
static bool fan_ps2_mode = false; // temporary disable dynamic fan control

static void get_temperature_c100(u32 _dev, u16 *c100)
{
	u32 _temp = 0;
	system_call_2(SC_GET_TEMPERATURE, (u64)(u32) _dev, (u64)(u32)&_temp);
	u32 ti = (_temp >> 24) & 0xFFU;
	u32 tf = (_temp >> 16) & 0xFFU;
	*c100 = (u16)(ti * 100U + ((tf * 100U + 128U) >> 8)); // °C x100 sem erro de transporte
}

static void get_temperature(u32 _dev, u8 *temp)
{
	u32 _temp;
	system_call_2(SC_GET_TEMPERATURE, (u64)(u32) _dev, (u64)(u32)&_temp); *temp = _temp >> 24; // return °C
}

#define AFL_CLK_LOCK_FILE		"/dev_hdd0/tmp/dfan_clk.lock"
static u8 afl_clk_lock_xmb_t = 0;

/* Guarda de opcode PPC32 antes de poke LV2 no PS3HEN (aceita li r3,1 = 0x38600001 ou branch bl original) */
static int afl_hen_opcode_can_patch(u64 val, u8 *out_need_poke)
{
	if(out_need_poke) *out_need_poke = 0;
	if(val == 0ULL || val == ~0ULL || val == 0xFFFFFFFF80010003ULL) return 0;
	u32 hi = (u32)(val >> 32);
	if(hi == 0x38600001U) return 1;
	if(((hi >> 26) == 18U) && ((hi & 3U) == 1U))
	{
		if(out_need_poke) *out_need_poke = 1;
		return 1;
	}
	return 0;
}

static void sys_sm_set_fan_policy(u8 unknown , u8 fan_mode, u8 fan_speed)
{
	if(is_ingame_first_15_seconds()) return; // skip fan control first 15secs in-game

	// syscon mode: 0, 1, 0x0
	// manual mode: 0, 2, fan_speed (0x33 - 0xFF)
	if(payload_ps3hen)
	{
		u64 cur = peekq(set_fan_policy_offset);
		u8 need_poke = 0;
		if(!afl_hen_opcode_can_patch(cur, &need_poke)) return;
		if(need_poke)
		{
			u64 enable_set_fan_policy = 0x3860000100000000ULL | (cur & 0xffffffffULL);
			lv2_poke_fan(set_fan_policy_offset, enable_set_fan_policy);
			system_call_3(SC_SET_FAN_POLICY, (u64) unknown, (u64) fan_mode, (u64) fan_speed);
			lv2_poke_fan(set_fan_policy_offset, cur);
		}
		else
		{
			system_call_3(SC_SET_FAN_POLICY, (u64) unknown, (u64) fan_mode, (u64) fan_speed);
		}
		return;
	}

	u64 enable_set_fan_policy = 0x3860000100000000ULL | (restore_set_fan_policy & 0xffffffffULL);

	lv2_poke_fan(set_fan_policy_offset, enable_set_fan_policy);
	system_call_3(SC_SET_FAN_POLICY, (u64) unknown, (u64) fan_mode, (u64) fan_speed);
	if(fan_mode == SYSCON_MODE) lv2_poke_fan(set_fan_policy_offset, restore_set_fan_policy);
}

static void sys_sm_get_fan_policy(u8 id, u8 *st, u8 *mode, u8 *speed, u8 *unknown)
{
	if(is_ingame_first_15_seconds()) return; // skip fan control first 15secs in-game

	if(payload_ps3hen)
	{
		u64 cur = peekq(get_fan_policy_offset);
		u8 need_poke = 0;
		if(!afl_hen_opcode_can_patch(cur, &need_poke)) return;
		if(need_poke)
		{
			u64 enable_get_fan_policy = 0x3860000100000000ULL | (cur & 0xffffffffULL);
			lv2_poke_fan(get_fan_policy_offset, enable_get_fan_policy);
			system_call_5(SC_GET_FAN_POLICY, (u64) id, (u64)(u32) st, (u64)(u32) mode, (u64)(u32) speed, (u64)(u32) unknown);
			lv2_poke_fan(get_fan_policy_offset, cur);
		}
		else
		{
			system_call_5(SC_GET_FAN_POLICY, (u64) id, (u64)(u32) st, (u64)(u32) mode, (u64)(u32) speed, (u64)(u32) unknown);
		}
		return;
	}

	u64 restore_get_fan_policy = peekq(get_fan_policy_offset); // sys 409 get_fan_policy
	u64 enable_get_fan_policy = 0x3860000100000000ULL | (restore_get_fan_policy & 0xffffffffULL);

	lv2_poke_fan(get_fan_policy_offset, enable_get_fan_policy);
	system_call_5(SC_GET_FAN_POLICY, (u64) id, (u64)(u32) st, (u64)(u32) mode, (u64)(u32) speed, (u64)(u32) unknown);
	lv2_poke_fan(get_fan_policy_offset, restore_get_fan_policy);
}

static void set_fan_speed(u8 new_fan_speed)
{
	if(fan_ps2_mode || ps2_classic_mounted) return; //do not change fan settings while PS2 game is mounted

	if(is_ingame_first_15_seconds()) return;

	if(get_fan_policy_offset)
	{
		{ PS3MAPI_ENABLE_ACCESS_SYSCALL8 }

		min_fan_speed = MIN_FANSPEED_8BIT;
		max_fan_speed = afl_emerg_fan100 ? AFL_MAX_FANSPEED_8BIT : PERCENT_TO_8BIT_UP(AFL_DEFAULT_MAX_FAN);
		if(max_fan_speed < PERCENT_TO_8BIT_UP(AFL_FANMAX_MIN)) max_fan_speed = PERCENT_TO_8BIT_UP(AFL_FANMAX_MIN);
		if(min_fan_speed > max_fan_speed) min_fan_speed = max_fan_speed;
		if(!max_temp && IS_INGAME && afl_man_ig_c100 > 0)
		{
			u32 base_c100 = (afl_man_c100 >= AFL_MAN_MIN_C100 && new_fan_speed == webman_config->man_speed)
				? (u32)afl_man_c100
				: (u32)afl_pwm_to_c100_1d(new_fan_speed);
			u32 tot_c100 = base_c100 + (u32)afl_man_ig_c100;
			if(tot_c100 > 10000U) tot_c100 = 10000U;
			new_fan_speed = afl_pct_c100_to_pwm((u16)tot_c100);
		}

		if(new_fan_speed < MIN_FANSPEED_8BIT)
		{
			u8 st, mode, unknown;
			u8 fan_speed8 = 0;
			sys_sm_get_fan_policy(0, &st, &mode, &fan_speed8, &unknown);
			fan_speed = RANGE(fan_speed8, min_fan_speed, max_fan_speed);
		}
		else
			fan_speed = RANGE(new_fan_speed, min_fan_speed , max_fan_speed);

		old_fan = fan_speed;
		sys_sm_set_fan_policy(0, MANUAL_MODE, fan_speed);

		{ PS3MAPI_DISABLE_ACCESS_SYSCALL8 }
	}
}

static void restore_fan(u8 set_syscon_mode)
{
	if(set_fan_policy_offset)
	{
		//pokeq(syscall_base + (u64) (130 * 8), backup[3]);
		//pokeq(syscall_base + (u64) (138 * 8), backup[4]);
		//pokeq(syscall_base + (u64) (379 * 8), backup[5]);

		{ PS3MAPI_ENABLE_ACCESS_SYSCALL8 }

		if(set_syscon_mode)
			sys_sm_set_fan_policy(0, SYSCON_MODE, 0); //syscon
		else // SET_PS2_MODE
		{
			/* Fase 2A: Modo PS2 com 3 modos explicitos (afl_ps2_modo):
			   - 0 (Auto SB): aplica afl_ps2_sessao_c100 (somente com AutoFan ativo e engines > 0).
			   - 1 (Manual) : respeita o valor manual explicito (16.0..100%) sem sobrescrever silenciosamente.
			   - 2 (SYSCON) : devolve o controle a tabela interna da SYSCON durante o jogo PS2. */
			if(afl_ps2_modo == AFL_PS2_MODO_SYSCON)
			{
				afl_ps2_aplicado_c100 = 0;
				sys_sm_set_fan_policy(0, SYSCON_MODE, 0); // PS2_SYSCON_MODE
				fan_ps2_mode = true;
			}
			else
			{
				const u16 max_c100 = (u16)webman_config->maxfan * 100U;
				u16 ps2_eff_c100;
				if(afl_ps2_modo == AFL_PS2_MODO_AUTO && DFAN_ENG_COUNT > 0 && webman_config->fanc && webman_config->man_speed == FAN_AUTO)
				{
					ps2_eff_c100 = (afl_ps2_sessao_c100 >= AFL_PS2_MIN_C100)
						? afl_ps2_sessao_c100
						: ((afl_ps2_c100 >= AFL_PS2_MIN_C100) ? afl_ps2_c100
							: afl_pwm_to_c100_1d(PERCENT_TO_8BIT_UP(webman_config->ps2_rate)));
					if(ps2_eff_c100 < AFL_PS2_MIN_C100) ps2_eff_c100 = AFL_PS2_MIN_C100;
					if(ps2_eff_c100 > max_c100) ps2_eff_c100 = max_c100;
					afl_ps2_c100 = ps2_eff_c100;
					afl_ps2_auto_ref_c100 = ps2_eff_c100;
				}
				else
				{
					u16 ps2_man = (afl_ps2_c100 >= AFL_PS2_MIN_C100)
						? afl_ps2_c100
						: ((webman_config->ps2_rate >= MIN_FANSPEED)
							? afl_pwm_to_c100_1d(PERCENT_TO_8BIT_UP(webman_config->ps2_rate))
							: AFL_PS2_MAN_DEF_C100);
					ps2_eff_c100 = ps2_man;
					if(ps2_eff_c100 < AFL_PS2_MIN_C100) ps2_eff_c100 = AFL_PS2_MIN_C100;
					if(ps2_eff_c100 > max_c100) ps2_eff_c100 = max_c100;
				}
				afl_ps2_aplicado_c100 = ps2_eff_c100;
				webman_config->ps2_rate = (u8)((ps2_eff_c100 + 50U) / 100U);
				sys_sm_set_fan_policy(0, MANUAL_MODE, afl_pct_c100_to_pwm(ps2_eff_c100)); // PS2_MODE
				fan_ps2_mode = true;
			}
		}

		{ PS3MAPI_DISABLE_ACCESS_SYSCALL8 }
	}
}

static u8 original_fanc = ENABLED;

static void enable_fan_control(u8 enable)
{
	if(enable == PS2_MODE_OFF)	ps2_classic_mounted = fan_ps2_mode = false; else
	if(enable == ENABLE_SC8)	webman_config->fanc = original_fanc;	else
	if(enable == ENABLE_AUTO2)	{ webman_config->fanc = ENABLED; webman_config->man_speed = FAN_AUTO; original_fanc = ENABLED; }	else
	if(enable <= ENABLED)		webman_config->fanc = enable;			else // 1 = ENABLED / 0 = SYSCON
	/* enable==TOGGLE_MODE*/	webman_config->fanc = (webman_config->fanc ? DISABLED : original_fanc);
	afl_af_modo = !webman_config->fanc ? 2U : ((webman_config->man_speed == FAN_AUTO) ? 3U : 1U);

	max_temp = 0; // syscon
	max_temp_eff = 0; max_temp_eff_c100 = 0; max_temp_rsx_eff_c100 = 0; max_temp_modo = 0; afl_ui_cena.cena_id = AFL_CENA_OUTRO; afl_ui_cena.pre_fase = 0;
	if(webman_config->fanc)
	{
		if(webman_config->man_speed == FAN_AUTO) max_temp = webman_config->dyn_temp;
		set_fan_speed(webman_config->man_speed);
	}
	else
	{
		restore_fan(SYSCON_MODE); //syscon
	}
	save_settings();

	if(enable != PS2_MODE_OFF)
	{
		show_status(STR_FANCTRL3, (webman_config->fanc));
	}

	if(enable == ENABLE_SC8) { PS3MAPI_ENABLE_ACCESS_SYSCALL8 }
}

static void reset_fan_mode(void)
{
	fan_ps2_mode = false;

	if(afl_man_c100 < AFL_MAN_MIN_C100 || afl_man_c100 > AFL_MAN_MAX_C100)
		afl_man_c100 = (u16)RANGE(webman_config->man_rate, MIN_FANSPEED, 95) * 100U;
	webman_config->man_rate  = (u8)((afl_man_c100 + 50U) / 100U);
	webman_config->man_speed = afl_pct_c100_to_pwm(afl_man_c100);
	webman_config->man_speed = RANGE(webman_config->man_speed, MIN_FANSPEED_8BIT, AFL_MAX_FANSPEED_8BIT);
	if(!afl_base_emg_ativo) set_fan_speed(webman_config->man_speed);

	if(max_temp) webman_config->man_speed = FAN_AUTO; // enable dynamic fan mode
}
