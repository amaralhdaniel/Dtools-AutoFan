// ============================================================================
// fanlite.h - ps3-DTOOLS Lite v5.6 sobre o webMAN MOD 1.47.50d (decisoes do Daniel, NOTAS_CONTEXTO secao 546, itens 1-16)
// Telemetria LOG_TEMP esquema v2 (compativel com v1 / grafico.html):
//  - Mantem as 23 colunas originais intactas na mesma ordem e formato (cols 1..23);
//  - Acrescenta 21 colunas ao final (cols 24..44) com tempo real em ms (dt_ms), registradores brutos originais
//    (syscall 383 raw_cell/raw_rsx em hex 32 bits; syscall 409 fan_reg st:md:sp:un em hex), PWM pedido e % com
//    2 casas decimais, alvos efetivos usados pelo controlador, derivadas (60 s, 120 s lenta e EMA) e estado interno
//    do Maquinista em tempo real;
//  - Identifica no cabecalho de boot/reinicio a versao exata do controlador compilado (AFCD_CTRL_ID / AFCD_CTRL_DESC
//    e data/hora do build) para diferenciar qual curva/controlador rodou apos reiniciar o console;
//  - Amostra 1 linha por passada (~3 s, 4x mais resolucao que os 12 s antigos) acumulada em buffer estatico em RAM
//    e gravada no disco a cada 4 passadas (~12 s, mesmo I/O de disco de antes), com flush imediato antes de eventos.
//
// O que este arquivo faz (tudo na thread do poll do webMAN, uma passada a cada ~3 s):
//  1. LEITURA com a fracao (syscall 383): byte alto = inteiro C, byte seguinte = fracao em 1/256 C; conta em double.
//  2. AUTO = CONTROLADOR DFAN (dfancontrol.h + syscon_dut.h): Seletor + Inicial (DUT_REF_TABLE) + Jumper + Maquinista.
//  3. FALHA DE SENSOR: carencia de 30 s por sensor; depois usa o outro; os dois sem leitura -> Fan max + aviso.
//  4. ACIMA DE 83 C: aviso do webMAN; no Manual/SYSCON >= 84 C passa para Automatico (R-08).
//  5. DESLIGAMENTO EM 85 C: 2 passadas seguidas sem cair + 2a leitura direta confirmando + fsync antes de desligar.
//  6. LOG_TEMP (/dev_hdd0/plugins/LOG_TEMP/LOG_TEMP.txt): esquema v2 (44 cols, 1 linha/3 s, flush/12 s, arquiva em 2 MB).
//  7. CARGA (so para o LOG; nao entra no controle): P_din / P_eq / classe L, M, P.
//  8. TABELA SYSCON (/dev_hdd0/plugins/LOG_TEMP/SYSCON_DUT_TABLES.txt) e PERFIL (/dev_hdd0/plugins/LOG_TEMP/AUTOFAN_PERFIL.txt).
//  9. CLOCK POR JOGO (/dev_hdd0/plugins/AUTOFAN_CLOCKS.txt; checkbox fa2_clkj): sob demanda, sem tabela em RAM.
// Nao ha leitura de SB (I2C) nem dependencia do VshFpsCounter nesta edicao.
// ============================================================================

#define AFL_VERSAO      "5.6"
#define AFL_LOG_SCHEMA  3                   // esquema v3: as mesmas 44 colunas do v2, compactadas (campo vazio = igual a linha anterior)
#define AFL_DIR         "/dev_hdd0/plugins/LOG_TEMP"
#define AFL_LOG         AFL_DIR "/LOG_TEMP.txt"
#define AFL_PERFIL      AFL_DIR "/AUTOFAN_PERFIL.txt"

#include "syscon_dut.h"
#include "dfan_kiss.h"
#include "dfan_presets_gen.h"
#include "dfan_clocks_gen.h"
#include "dfan_diag.h"
#define AFL_CLOCKS        AFL_DIR "/AUTOFAN_CLOCKS.txt"
#define AFL_CLOCKS_LEGADO "/dev_hdd0/plugins/AUTOFAN_CLOCKS.txt"
#define AFL_LOG_MAX     (2048UL * 1024UL)   // 2 MB (~6,5 h a 1 linha / 3 s): arquiva e comeca outro
#define AFL_TK          DFAN_KISS_TK        // passadas por 3 s (3 = laco de 1 s)
#define AFL_P(n)        ((n) * AFL_TK)
#define AFL_LOG_CADA    1                   // passadas por linha (todas as passadas do controlador, 1 s)
#define AFL_LOG_FLUSH   12                  // descarrega o buffer em RAM a cada 12 linhas gravadas (~12 s ou mais com linhas somadas)
#define AFL_CARENCIA    AFL_P(10)           // passadas (~30 s) com a ultima leitura valida de um sensor
#define AFL_AVISO_CADA  AFL_P(40)           // passadas entre os baloes de aviso (como o webMAN)
#define AFL_GRAVA_MIN   AFL_P(20)           // passadas (~60 s) entre gravacoes da curva
#define AFL_JANELA_JOGO AFL_P(20)           // passadas (~60 s) depois de entrar no jogo sem gravar a curva
#define AFL_V3_NC       47                  // colunas do LOG (44 base + 45:sb_c + 46:fan_delta + 47:soak_pct)
#ifndef AFL_SB_ENABLE
#define AFL_SB_ENABLE   1                   // Leitura SB (syscall 383 zona 0x14) ativa (XMB / pos-15 s jogo; 0 = modo compativel)
#endif
#define AFL_SB_DEV      0x14U               // syscall 383 zona 0x14 (Southbridge; so compilada se AFL_SB_ENABLE != 0)
#define AFL_SB_CADA     AFL_P(4)            // 12 passadas de 1 s (~12 s) entre leituras da SB
#define AFL_V3_CAMPO    24                  // tamanho maximo de um campo (compactado)
#define AFL_V3_CHAVE    60                  // linhas entre linhas completas (ponto de partida para ler o arquivo)
#define AFL_V3_SOMA_MS  60000               // linha repetida soma no maximo 60 s antes de ser gravada

// ---------------------------------------------------------------------------- estado
static dfan_kiss_st_t  afl_kiss;
static dfan_purge_st_t     afl_pg;
static afl_pat_guarda_st_t afl_pat_gd;
static afl_soak_st_t       afl_soak;
static afl_piso_st_t       afl_piso_st;
static afl_alvo_var_st_t   afl_av_st;
static afl_diag_st_t       afl_diag;
static char                afl_io_scratch[4096];
static u8                  afl_diag_sess_eng[32];
static u8                  afl_diag_sess_base = 0;
static void afl_diag_salva(u8 forcar);
static void afl_diag_ev(char modo, const char *alvo, const char *tipo, const char *det, u8 critico);
static void afl_diag_inc_now(const char *alvo, int metrica);
static u8              afl_engine_ant = 0xFF;
/* Rastreamento leve de tendencia no Guarda (usado por engines com flag DFAN_EF_GD_TREND) */
static double          afl_gd_tc[16], afl_gd_tr[16];
static u8              afl_gd_idx = 0, afl_gd_cnt = 0;
static double          afl_gd_vc = 0.0, afl_gd_vr = 0.0;
static void afl_engine_sync_flags(void)
{
	afl_engine_idx = (u8)dfan_engine_sanitiza((int)afl_engine_idx);
	strcopy(afl_engine_nome, dfan_engine_nome((int)afl_engine_idx));
	afl_modo_kiss = (dfan_engine_count() > 0) ? 1 : 0;
}
static double afl_max_d(double a, double b) { return (a >= b) ? a : b; }
static int    afl_clamp_i(int v, int lo, int hi) { return (v < lo) ? lo : ((v > hi) ? hi : v); }
static int    afl_arred_i(double x) { return (int)((x >= 0.0) ? (x + 0.5) : (x - 0.5)); }
static int    afl_dut_anc_idx(void)
{
	int k, k_ref = 0;
	if(DUT_REF_TABLE.n_passos < 3) return -1;
	for(k = 0; k < DUT_REF_TABLE.n_passos - 1; k++)
		if(DUT_REF_TABLE.p[k].duty_pwm >= 70) { k_ref = k; break; }
	if(k_ref <= 0) k_ref = 1;
	return k_ref;
}
static int    afl_dut_anc_pwm(void)
{
	int k = afl_dut_anc_idx();
	return (k >= 0 && k < DUT_REF_TABLE.n_passos) ? DUT_REF_TABLE.p[k].duty_pwm : 72;
}
static int    afl_dut_next_pwm(void)
{
	int k = afl_dut_anc_idx();
	return (k >= 0 && k + 1 < DUT_REF_TABLE.n_passos) ? DUT_REF_TABLE.p[k + 1].duty_pwm : 77;
}
static u8   afl_ini = 0;                     // 0 = ainda nao iniciou (DUT_REF_TABLE, perfil, LOG)
static u32  afl_n = 0;                       // passadas desde que o webMAN iniciou
static double afl_t1 = 0.0, afl_t2 = 0.0;    // ultima leitura valida (C, com a fracao)
static u32  afl_raw1 = 0, afl_raw2 = 0;      // registrador 32 bits da ultima leitura valida (syscall 383)
static u8   afl_ok1 = 0, afl_ok2 = 0;        // 1 = leitura fresca do sensor nesta passada (0 = carencia/cache)
static u16  afl_f1 = 0, afl_f2 = 0;          // passadas seguidas sem leitura de cada sensor
static u8   afl_sem = 0, afl_sem_av = 0;     // 1 = os dois sem leitura alem da carencia; aviso ja mostrado
static double afl_tprev = 0.0;               // mais quente da passada anterior (desligamento)
static u8   afl_dcnt = 0;                    // passadas seguidas >= 85 C subindo ou parada
/* Avisos e pre-corte agora gerenciados pela maquina de Emergencia V11 */
static s8   afl_ig = -1, afl_p2 = -1;        // cena da passada anterior (-1 = ainda nao vista)
static char afl_modo_ant = 0;                // modo anterior ('A','M','S','P') para registrar trocas no LOG
static u16  afl_ac_ant = 0, afl_ar_ant = 0, afl_ax_ant = 0, afl_tl_ant = 0; // ultimos alvos/tol em centesimos (detecta troca via combo/setup)
static u16  afl_cena_n = 0;                  // passadas desde a ultima troca de cena
static u8   afl_pwm4[4] = {0, 0, 0, 0};      // janela deslizante dos ultimos 4 PWMs (compatibilidade com v1)
static char afl_mot4[5] = "----";            // janela deslizante dos ultimos 4 motivos (compatibilidade com v1)
static u8   afl_k4 = 0;

static u8   afl_pf_orig = 0; static u16 afl_pf_t = 0;         // perfil auto-ajustavel: 0=padrao 1=arquivo 2=invalido; passadas desde gravacao
static volatile u8 afl_salvando = 0;         // trava leve durante setup_parse_settings/read_settings (evita ler struct zerada)
static int  afl_pwm_req = -1;                // PWM devolvido pelo dfan_passo nesta passada (-1 = fora de Auto)
// buffer em RAM do LOG_TEMP (evita I/O extra mesmo amostrando a cada 3 s)
static char afl_lbuf[2048];
static u16  afl_lbuf_len = 0;
static u8   afl_lbuf_n = 0;
static u8   afl_log_ativo_ant = 0;           // detecta liga/desliga efetivo de logs (checkbox ou emergencia)

/* Leitura leve da Southbridge (syscall 383 zona 0x14 a cada ~12 s na XMB ou pos-15 s de jogo -> T_chassi V12 + telemetria) */
static s8   afl_sb_ok    = 0;                // 0=nao sondada, 1=ativa, -1=indisponivel/desativada nesta sessao
static u32  afl_sb_raw   = 0;                // ultimo registrador bruto valido da SB
#if AFL_SB_ENABLE
static u8   afl_sb_cnt   = 0;                // contador de segundos ate proxima leitura (12 s)
#endif
static u8   afl_sb_err   = 0;                // falhas consecutivas (3 -> desativa na sessao)

/* Estado da funcao EMERGENCIA Universal (V11) */
#define AFL_EMG_ROT_ALTA   0x01  /* Flag 1: rotacao alta corrigida pelo console/alvo (fator >= 1.00 ou teto) */
#define AFL_EMG_SEM_RESP   0x02  /* Flag 2: persistencia Acima da Faixa (e > tol) sem queda real */
#define AFL_EMG_TEMP_CRIT  0x04  /* Flag 3: patamar webMAN >= 80.0 C (silencioso) / >= 81.5 C (alerta + 100%) */
#define AFL_EMG_SENSOR     0x08  /* Flag 4: falha de leitura de 1 ou 2 sensores alem da carencia (30 s) */

#define AFL_EMG_VAL_JAN_S  10    /* s por validacao de (Flag 1 + Flag 2) */
#define AFL_EMG_VAL_REQ    3     /* 3 validacoes consecutivas (30 s) para balao garantido abaixo de 81.5 C */
#define AFL_EMG_REC_S      30    /* 30 s estavel na faixa segura para encerrar emergencia */
#define AFL_EMG_AVISO_CD_S 45    /* s entre repeticoes de balao de emergencia */

static u8     afl_emg_estagio   = 0;   /* 0=normal, 1=caixa-preta silenciosa, 2=alerta visivel */
static u8     afl_emg_flags     = 0;   /* bitmask AFL_EMG_* atual */
static u16    afl_emg_alv_car   = 0;   /* V14 R1: s de carencia p/ ACIMA_FAIXA apos reducao manual de alvo (tmax < 80 C) */
static double afl_emg_fator     = 0.0; /* fator_emergencia = pct_atual / pct_lim_alta */
/* Memoria de sessao para falha de 2 sensores */
static int    afl_emg_ult_pwm   = 72;
static double afl_emg_ult_v     = 0.0;
static double afl_emg_ult_e     = 0.0;
static dfan_emg_st_t afl_emg_st;
static u8     afl_emg_st_ini    = 0;

static void afl_emerg_sanitiza_cfg(void)
{
	afl_emerg_idx = (u8)dfan_emerg_sanitiza((int)afl_emerg_idx);
	afl_emerg_teste = afl_emerg_teste ? 1 : 0;
	if(!afl_emerg_teste)
	{
		afl_emerg_atuar   = 1;
		afl_emerg_desl_en = 1;
		if(afl_emerg_temp_c100 < 7500U || afl_emerg_temp_c100 > 8400U) afl_emerg_temp_c100 = AFL_EMG_TEMP_DEF_C100;
		if(afl_emerg_desl_c100 < 7800U || afl_emerg_desl_c100 > 8600U) afl_emerg_desl_c100 = AFL_EMG_DESL_DEF_C100;
	}
	else
	{
		afl_emerg_atuar   = afl_emerg_atuar   ? 1 : 0;
		afl_emerg_desl_en = afl_emerg_desl_en ? 1 : 0;
		if(afl_emerg_temp_c100 < 5500U || afl_emerg_temp_c100 > 8400U) afl_emerg_temp_c100 = AFL_EMG_TEMP_DEF_C100;
		if(afl_emerg_desl_c100 < 5800U || afl_emerg_desl_c100 > 8600U) afl_emerg_desl_c100 = AFL_EMG_DESL_DEF_C100;
	}
	if(afl_emerg_desl_c100 < afl_emerg_temp_c100 + 100U)
	{
		afl_emerg_desl_c100 = afl_emerg_temp_c100 + 100U;
		if(afl_emerg_desl_c100 > 8600U) afl_emerg_desl_c100 = 8600U;
	}
}
// carga
static double afl_ts = 0.0;                  // RSX suavizada (~25 s)
static double afl_tsr[8]; static u8 afl_tsr_i = 0, afl_tsr_n = 0;   // anel de 8 passadas (24 s) para a derivada
static double afl_eq_min = 0, afl_eq_max = 0; static u8 afl_eq_fmin = 0, afl_eq_fmax = 0; static u8 afl_eq_n = 0;
static double afl_pdin = -1.0, afl_peq = -1.0;
// clock por jogo
static char afl_clk_key[12] = "";            // cena tratada pelo Clock por jogo (codigo PS3, "PS1" ou "PS2"; vazio = nenhuma)
static u8   afl_clk_wd_tent = 0;             // tentativas do watchdog de clock na cena atual (max 3)
static u16  afl_clk_wd_cd   = 0;             // cooldown em passadas entre reaplicacoes do watchdog (>= 15 s)
static u8   afl_clk_wd_av   = 0;             // 1 = aviso de limite de 3 tentativas ja gravado nesta cena
static char afl_id_ev[12] = "";              // ultimo ID registrado em evento (detecta atualizacao apos wait_for_title_id)

// ---------------------------------------------------------------------------- utilitarios
static u64 afl_tbf = 0;
static u64 afl_tb_prev = 0;
#ifndef AFL_TB_READ
static u64 afl_tb_read(void) { u64 tb; __asm__ volatile ("mftb %0" : "=r" (tb)); return tb; }
#define AFL_TB_READ() afl_tb_read()
#endif
static u64 afl_tb_now(void)   // timebase do Cell (~79,8 MHz; frequencia pela syscall 147)
{
	if(!afl_tbf) { u64 f = 0; { system_call_0(147); f = (u64)p1; } afl_tbf = ((f >= 10000000ULL) && (f <= 1000000000ULL)) ? f : 79800000ULL; }
	u64 tb = AFL_TB_READ();
	for(int k = 0; (k < 3) && !(u32)tb; k++) tb = AFL_TB_READ();
	return tb;
}
static u32 afl_up_s(void) { return (u32)(afl_tb_now() / afl_tbf); }
static u32 afl_dt_ms(void)    // milissegundos exatos desde a passada anterior
{
	const u64 tb = afl_tb_now();
	if(!afl_tb_prev || tb < afl_tb_prev) { afl_tb_prev = tb; return 0; }
	const u64 dt = tb - afl_tb_prev;
	afl_tb_prev = tb;
	return (u32)((dt * 1000ULL) / afl_tbf);
}

static void afl_agora(char *data, char *hora)   // "AAAA-MM-DD" e "HH:MM:SS" (hora local)
{
	CellRtcDateTime t; cellRtcGetCurrentClockLocalTime(&t);
	snprintf(data, 12, "%04i-%02i-%02i", t.year, t.month, t.day);
	snprintf(hora, 10, "%02i:%02i:%02i", t.hour, t.minute, t.second);
}

static int afl_pct(int pwm) { return (pwm * 100 + 127) / 255; }

static void afl_dec(char *out, double v, int casas)   // double -> texto com "casas" decimais (o printf do webMAN nao formata float)
{
	if(v > 99999.0) v = 99999.0; else if(v < -99999.0) v = -99999.0;
	u32 m = 1; for(int i = 0; i < casas; i++) m *= 10;   // casas <= 4: cabe com folga em u32
	const u32 x = (u32)((v < 0 ? -v : v) * (double)m + 0.5);
	int n = snprintf(out, 10, "%s%u", (v < 0 && x) ? "-" : "", (unsigned)(x / m));
	if(casas)
	{
		u32 f = x % m; out[n++] = '.';
		for(int i = casas - 1; i >= 0; i--) { out[n + i] = (char)('0' + (f % 10)); f /= 10; }
		out[n + casas] = 0;
	}
}

static void afl_raw_txt(char *out, u32 raw)   // registrador -> graus com as 8 casas exatas (fracao em 1/256 = 0,00390625)
{
	snprintf(out, 24, "%i.%08i", (int)(raw >> 24), (int)(((raw >> 16) & 0xFF) * 390625));
}

static void afl_limpa(char *dst, int n, const char *src)   // tira ';', aspas e controle (campo do LOG / do arquivo)
{
	int j = 0;
	for(int i = 0; src && src[i] && (j < n - 1); i++) { char c = src[i]; if((u8)c < 32 || c == ';' || c == '"' || c == '=') c = ' '; dst[j++] = c; }
	dst[j] = 0; while(j && dst[j - 1] == ' ') dst[--j] = 0;
}

// ---------------------------------------------------------------------------- modo PS2 Hibrido (V11): relativo a XMB + SYSCON DUT/arquitetura
static int afl_hw_subcode = 0; /* 0x0001..0x000F (detectado via EID0/IDPS/DUT) */

static int afl_hw_subcode_atual(void)
{
	if(afl_hw_subcode > 0) return afl_hw_subcode;
#ifdef SPOOF_CONSOLEID
	{
		u64 idps0 = eid0_idps[0] ? eid0_idps[0] : IDPS[0];
		if(idps0) { int s = (int)(idps0 & 0xFFFFULL); if(s > 0) return s; }
	}
#endif
	if(DUT_REF_TABLE.hw_subcode > 0) return DUT_REF_TABLE.hw_subcode;
	return 0x0001; /* fallback COK-001 EE+GS */
}

static void afl_ps2_fatores_hw(double *k_ps2, double *f_lit)
{
	const int sub = afl_hw_subcode_atual();
	if(sub <= 0x0002)      { *k_ps2 = 1.05; *f_lit = 1.00; } /* CECHA/B (COK-001, 90nm, EE+GS nativo = jogo medio) */
	else if(sub <= 0x0004) { *k_ps2 = 1.10; *f_lit = 1.00; } /* CECHC/E (COK-002, 90nm, GS + ps2_gxemu) */
	else if(sub <= 0x0008) { *k_ps2 = 1.14; *f_lit = 0.94; } /* CECHG..L (65nm, ps2_netemu software) */
	else                   { *k_ps2 = 1.14; *f_lit = 0.85; } /* Slim / Super Slim (45nm, ps2_netemu software) */
}

/* V14 R7-v10 UI4b: Modo PS2 Cruzeiro Longo — usa Alvo Cell BE, Alvo RSX, Tolerancia, SB e guarda de pasta RSX (sem depender do Perfil) */
static int afl_ps2_p_anc_raw(void)
{
	int p = afl_ini ? afl_dut_anc_pwm() : 72;
	if(p < 64)  p = 64;
	if(p > 204) p = 204;
	return p;
}

static int afl_ps2_dt_sb_c100(void)
{
	if(afl_sb_c100 < 2000U || afl_sb_c100 > 8000U) return 0;
	const double sb = (double)afl_sb_c100 / 100.0;
	double dt = 0.0;
	if(sb > 50.8)
	{
		/* Sala quente ou chassi ja encharcado: protege imediatamente */
		dt = sb - 50.8;
		if(dt > 10.0) dt = 10.0;
	}
	else
	{
		const u32 up = afl_up_s();
		if(up >= 600U && afl_ini && afl_kiss.xmb_calm_n >= 45)
		{
			/* Sala fria confirmada apos estabilizacao termica (>= 10 min e |dSB/dt| <= 0.15 C/min) */
			dt = sb - 50.8;
			if(dt < -5.0) dt = -5.0;
		}
		else if(up < 600U && afl_boot_frio)
		{
			/* Boot frio em sala quente (RSX < 52 C descartou warm reboot): compara com curva SB esperada a 25 C */
			const double sb_esp = 41.0 + (9.8 * (double)up) / ((double)up + 150.0);
			if(sb > sb_esp + 1.5)
			{
				dt = (sb - sb_esp) * 0.85;
				if(dt > 8.0) dt = 8.0;
			}
		}
	}
	return (int)((dt >= 0.0) ? (dt * 100.0 + 0.5) : (dt * 100.0 - 0.5));
}

static int afl_ps2_kxmb_int(u8 *usou_sessao)
{
	double k_ps2 = 1.05, f_lit = 1.00;
	afl_ps2_fatores_hw(&k_ps2, &f_lit);
	(void)k_ps2;
	const int p_anc = afl_ps2_p_anc_raw();
	const double pb = 30.0 * ((double)p_anc / 72.0);
	const double dt_sb = (double)afl_ps2_dt_sb_c100() / 100.0;
	const double tb_xmb = 41.5 + dt_sb;
	const double a_xmb = (afl_xmb_c100 >= AFL_ALVO_MIN_C100 && afl_xmb_c100 <= AFL_ALVO_MAX_C100)
		? ((double)afl_xmb_c100 / 100.0) : ((double)AFL_ALVO_XMB_PADRAO_C100 / 100.0);

	int eq_ps2 = 0, fmax_p = 255;
	double eq_t = a_xmb, eq_tb = tb_xmb;
	if(afl_ini && afl_kiss_ativo() && afl_kiss.xmb_eq_ok)
	{
		eq_ps2 = afl_kiss.xmb_eq_pwm;
		eq_t   = (afl_kiss.xmb_eq_temp >= 60.0) ? afl_kiss.xmb_eq_temp
		       : ((afl_kiss.xmb_eq_alvo >= 60.0) ? afl_kiss.xmb_eq_alvo : a_xmb);
		eq_tb  = 41.5 + afl_kiss.xmb_eq_dtsb;
		fmax_p = afl_kiss.fanmax;
	}
	/* Camada 1: equilibrio real da XMB na sessao (congelado pos-600s, imune a troca de alvo XMB) */
	if(eq_ps2 >= 50 && eq_ps2 <= fmax_p && eq_t >= 60.0 && (double)eq_ps2 > pb + 8.0)
	{
		double kx = (eq_t - eq_tb) * ((double)eq_ps2 - pb);
		if(kx < 400.0)  kx = 400.0;
		if(kx > 3000.0) kx = 3000.0;
		if(usou_sessao) *usou_sessao = 1;
		return (int)(kx + 0.5);
	}
	/* Camada 2: ancora nominal DUT_REF_TABLE + fator de litografia */
	{
		double pe = (double)p_anc * f_lit - pb;
		if(pe < 12.0) pe = 12.0;
		double kx = (67.50 - 41.50) * pe;
		if(usou_sessao) *usou_sessao = 0;
		return (int)(kx + 0.5);
	}
}

static u16 afl_ps2_calc_c100_ex(u8 *usou_sessao)
{
	double k_ps2 = 1.05, f_lit = 1.00;
	afl_ps2_fatores_hw(&k_ps2, &f_lit);
	(void)f_lit;

	const double a_cell = (afl_cell_c100 >= AFL_ALVO_MIN_C100 && afl_cell_c100 <= AFL_ALVO_MAX_C100)
		? ((double)afl_cell_c100 / 100.0)
		: ((webman_config->dyn_temp >= AFL_ALVO_MIN && webman_config->dyn_temp <= AFL_ALVO_MAX)
			? (double)webman_config->dyn_temp : ((double)AFL_ALVO_CELL_PADRAO_C100 / 100.0));
	const double a_rsx  = (afl_rsx_c100 >= AFL_ALVO_MIN_C100 && afl_rsx_c100 <= AFL_ALVO_MAX_C100)
		? ((double)afl_rsx_c100 / 100.0)
		: ((webman_config->fa2_rsx >= AFL_ALVO_MIN && webman_config->fa2_rsx <= AFL_ALVO_MAX)
			? (double)webman_config->fa2_rsx : ((double)AFL_ALVO_RSX_PADRAO_C100 / 100.0));
	const double tol    = (afl_tol_c100 >= AFL_TOL_MIN_C100 && afl_tol_c100 <= AFL_TOL_MAX_C100)
		? ((double)afl_tol_c100 / 100.0) : ((double)AFL_TOL_PADRAO_C100 / 100.0);

	const int p_anc = afl_ps2_p_anc_raw();
	const double pb = 30.0 * ((double)p_anc / 72.0);
	const double dt_sb = (double)afl_ps2_dt_sb_c100() / 100.0;
	const double tb_ps2 = 42.0 + dt_sb;
	const double m_pasta = (double)afl_ps2_pasta_c100 / 100.0;

	const double t_meta_c = a_cell + 0.45 * tol;
	const double t_meta_r = a_rsx  + 0.45 * tol + 1.25;
	const double t_meta   = ((t_meta_c < t_meta_r) ? t_meta_c : t_meta_r) - m_pasta;

	const double k_xmb = (double)afl_ps2_kxmb_int(usou_sessao);
	const double k_ps2_eff = k_ps2 * k_xmb;
	double denom = t_meta - tb_ps2;
	if(denom < 8.0) denom = 8.0;

	int pwm = (int)(pb + k_ps2_eff / denom + 0.5);
	int lo_pct = (int)webman_config->minfan;
	int hi_pct = (dt_sb >= 5.0) ? 50 : 45; /* 45% padrao; libera ate 50% em calor severo (SB > 55.8 C) */
	if(lo_pct < MIN_FANSPEED) lo_pct = MIN_FANSPEED;
	if(hi_pct > (int)webman_config->maxfan) hi_pct = (int)webman_config->maxfan;
	if(lo_pct > hi_pct) lo_pct = hi_pct;
	const int p_lo = (int)PERCENT_TO_8BIT_UP(lo_pct);
	const int p_hi = (int)PERCENT_TO_8BIT_UP(hi_pct);
	if(pwm < p_lo) pwm = p_lo;
	if(pwm > p_hi) pwm = p_hi;
	return afl_pwm_to_c100_1d((u8)pwm);
}
static u16 afl_ps2_calc_c100(void) { return afl_ps2_calc_c100_ex(NULL); }

/* Helpers da UI minimalista /setup.ps3 (V14 R7-v10 UI4: 5 perfis + 6 Customizado, tabela intermediaria CELL/RSX + clock RSX) */
static int afl_ui_nm_int(const char *s, int defv)
{
	int v = 0, dig = 0;
	if(!s) return defv;
	while(*s >= '0' && *s <= '9') { v = v * 10 + (int)(*s - '0'); s++; dig++; }
	return dig ? v : defv;
}

static int afl_ui_p_anc(void)
{
	int p = afl_ini ? afl_dut_anc_pwm() : 72;
	if(p < 64)  p = 64;
	if(p > 204) p = 204;
	return p;
}

static int afl_ui_gpu_jogo_mhz(void)
{
#ifdef OVERCLOCKING
	int m = 50 * (int)(webman_config->gpu2_core);
	if(m >= 300 && m <= 1200) return m;
#endif
	return 500; /* 0 = clock padrao 500 MHz */
}

/* Deltas termicos intermediarios por litografia (centesimos de C) e diferenca RSX-CELL a 500 MHz */
static void afl_ui_hw_deltas(int *dx_c100, int *dc_c100, int *dr_c100, int *drc500_c100)
{
	const int cnm = afl_ui_nm_int(afl_cell_nm, 90);
	const int rnm = (afl_rsx_nm_num > 0) ? (int)afl_rsx_nm_num : afl_ui_nm_int(afl_rsx_nm, 90);
	/* V5.1.5: alvos de fabrica fixos em C para qualquer modelo/litografia (Fat, Frankenstein, Slim) */
	const int dc = 0;
	const int dr = 0;
	const int dx = 0;
	int drc = 550; /* CEL90/RSX90 @ 500 MHz: RSX ~ +5.50 C acima do CELL */
	if(cnm >= 90)
	{
		if(rnm >= 90)      drc =  550;
		else if(rnm >= 65) drc = -450;  /* Frankenstein 65nm */
		else               drc = -1500; /* Frankenstein 45/40/28nm: CELL 70 C vs RSX 55 C */
	}
	else if(cnm >= 65)
	{
		drc = (rnm >= 90) ? 950 : ((rnm >= 65) ? 0 : -1050);
	}
	else
	{
		drc = (rnm >= 65) ? 400 : ((rnm >= 35) ? -550 : -950);
	}
	if(dx_c100)     *dx_c100     = dx;
	if(dc_c100)     *dc_c100     = dc;
	if(dr_c100)     *dr_c100     = dr;
	if(drc500_c100) *drc500_c100 = drc;
}

/* Correcao de Boost (PWM) pelo clock da RSX (+2.75 C / +50 MHz) somente quando RSX domina */
static int afl_ui_boost_clk_dpwm(int gpu_mhz)
{
	const int rnm = (afl_rsx_nm_num > 0) ? (int)afl_rsx_nm_num : afl_ui_nm_int(afl_rsx_nm, 90);
	int drc500 = 550;
	afl_ui_hw_deltas(NULL, NULL, NULL, &drc500);
	if(rnm >= 90)
	{
		/* RSX 90nm calibrado em 450 MHz: +2 PWM por +50 MHz acima de 450 (-2..+6 PWM) */
		int num = (gpu_mhz - 450) * 2;
		int d   = (num >= 0) ? ((num + 25) / 50) : ((num - 25) / 50);
		if(d < -2) d = -2;
		if(d >  6) d =  6;
		return d;
	}
	if(gpu_mhz <= 500) return 0;
	/* RSX <= 65nm (Frankenstein / DIA002 / Slim): so adiciona Boost se OC fizer RSX superar CELL */
	const int drc_eff = drc500 + ((gpu_mhz - 500) * 275) / 50;
	if(drc_eff <= 0) return 0;
	int d = (drc_eff + 100) / 200;
	if(d > 6) d = 6;
	return d;
}

#if DFAN_EMBED_PRESETS_N == 0
static void afl_ui_perfil_alvos(u8 pos, u16 *xmb_o, u16 *cell_o, u16 *rsx_o, u16 *bst_o)
{
	/* Posicoes 1..2 (idx 0..1): Frio (65.25), Suave (69.75 - padrao) */
	static const u16 bx[2] = { 6275, 6725 };
	static const u16 bc[2] = { 6525, 6975 };
	static const u16 br[2] = { 6675, 7125 };
	static const s8  dp[2] = {   19,   -2 }; /* relativo a P_anc DUT (@450MHz: 35.7%, 27.5%) */
	const u8 idx = (pos >= 1 && pos <= 2) ? (u8)(pos - 1) : 1;
	int dx = 0, dc = 0, dr = 0;
	afl_ui_hw_deltas(&dx, &dc, &dr, NULL);
	u16 x = (u16)((int)bx[idx] + dx);
	u16 c = (u16)((int)bc[idx] + dc);
	u16 r = (u16)((int)br[idx] + dr);
	int pw = afl_ui_p_anc() + (int)dp[idx] + afl_ui_boost_clk_dpwm(afl_ui_gpu_jogo_mhz());
	if(pw < 64)  pw = 64;
	if(pw > 204) pw = 204;
	if(xmb_o)  *xmb_o  = x;
	if(cell_o) *cell_o = c;
	if(rsx_o)  *rsx_o  = r;
	if(bst_o)  *bst_o  = afl_pwm_to_c100_1d((u8)pw);
}
#endif

static void afl_presets_ordena(void)
{
	for(u8 i = 1; i < afl_presets_n; i++)
	{
		afl_preset_t key = afl_presets[i];
		int ki = 0, kd = 0;
		afl_preset_calc_nome(NULL, key.xmb_c100, key.cell_c100, key.rsx_c100, &ki, &kd);
		int j = (int)i - 1;
		while(j >= 0)
		{
			int ji = 0, jd = 0;
			afl_preset_calc_nome(NULL, afl_presets[j].xmb_c100, afl_presets[j].cell_c100, afl_presets[j].rsx_c100, &ji, &jd);
			if(ji > ki || (ji == ki && jd > kd) || (ji == ki && jd == kd && afl_presets[j].xmb_c100 > key.xmb_c100))
			{
				afl_presets[j + 1] = afl_presets[j];
				j--;
			}
			else break;
		}
		afl_presets[j + 1] = key;
	}
}

static int afl_presets_busca_nome(const char *nome)
{
	if(!nome || !nome[0]) return -1;
	for(u8 i = 0; i < afl_presets_n; i++)
	{
		if(!strcmp(afl_presets[i].nome, nome)) return (int)i;
	}
	return -1;
}

static int afl_presets_padrao_idx(void)
{
	for(u8 i = 0; i < afl_presets_n; i++)
	{
		if(afl_presets[i].padrao) return (int)i;
	}
	return (afl_presets_n > 0) ? ((int)afl_presets_n - 1) : 0;
}

/* afl_presets_io_buf unificado em afl_io_scratch[4096] sob afl_io_mtx */

static int afl_p8_parse_int(const char **pp, int *ok_o)
{
	const char *p = *pp;
	int neg = 0, v = 0, dig = 0;
	while(*p == ' ' || *p == '\t') p++;
	if(*p == '-') { neg = 1; p++; }
	else if(*p == '+') p++;
	if(p[0] == '0' && (p[1] == 'x' || p[1] == 'X'))
	{
		p += 2;
		while((*p >= '0' && *p <= '9') || (*p >= 'a' && *p <= 'f') || (*p >= 'A' && *p <= 'F'))
		{
			int d = (*p <= '9') ? (*p - '0') : ((*p <= 'F') ? (*p - 'A' + 10) : (*p - 'a' + 10));
			v = (v << 4) | d;
			dig = 1;
			p++;
		}
	}
	else
	{
		while(*p >= '0' && *p <= '9')
		{
			v = v * 10 + (*p - '0');
			dig = 1;
			p++;
		}
	}
	*pp = p;
	if(ok_o) *ok_o = dig;
	return neg ? -v : v;
}

static void afl_p8_parse_cfg_buf(const char *buf)
{
#if DFAN_HAS_P8 > 0
	const char *p = buf;
	if(!buf) return;
	while(*p)
	{
		while(*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') p++;
		if(!*p) break;
		const char *eol = p;
		while(*eol && *eol != '\r' && *eol != '\n') eol++;
		if(!strncmp(p, "# @P8CFG ", 9))
		{
			const char *q = p + 9;
			char enm[16];
			int en = 0;
			while(q < eol && *q != '=' && *q != ' ' && en < 15) enm[en++] = *q++;
			enm[en] = 0;
			if(q < eol && *q == '=' && en > 0)
			{
				int eidx = dfan_engine_find_by_name(enm);
				if(eidx >= 0 && dfan_engine_is_p8(eidx))
				{
					dfan_p8_cfg_t *c = dfan_p8_cfg_get(eidx);
					if(c)
					{
						int vals[8], ok = 1, k;
						q++;
						for(k = 0; k < 8; k++)
						{
							int d = 0;
							vals[k] = afl_p8_parse_int(&q, &d);
							if(!d) { ok = 0; break; }
							if(k < 7) { if(*q == ',') q++; else { ok = 0; break; } }
						}
						if(ok)
						{
							for(k = 0; k < 8; k++) c->p[k] = (short)vals[k];
							if(*q == ';') { int d = 0, bv; q++; bv = afl_p8_parse_int(&q, &d); if(d) c->bias_c100 = (short)bv; }
							if(*q == ';') { int d = 0, mv; q++; mv = afl_p8_parse_int(&q, &d); if(d) c->mods = (unsigned char)(mv & 0xFF); }
							if(*q == ';') { int d = 0, lv; q++; lv = afl_p8_parse_int(&q, &d); if(d) c->lock = lv ? 1U : 0U; }
							dfan_p8_cfg_sanitiza(eidx, c);
						}
					}
				}
			}
		}
		p = eol;
	}
#else
	(void)buf;
#endif
}

static int afl_p8_parse_query(const char *param, int eidx)
{
#if DFAN_HAS_P8 > 0
	const char *q;
	dfan_p8_cfg_t *c;
	int vals[8], k, ok = 1;
	if(!param || eidx < 0 || !dfan_engine_is_p8(eidx)) return 0;
	q = strstr(param, "p8v=");
	if(!q) return 0;
	c = dfan_p8_cfg_get(eidx);
	if(!c) return 0;
	q += 4;
	for(k = 0; k < 8; k++)
	{
		int d = 0;
		vals[k] = afl_p8_parse_int(&q, &d);
		if(!d) { ok = 0; break; }
		if(k < 7) { if(*q == ',') q++; else { ok = 0; break; } }
	}
	if(!ok) return 0;
	for(k = 0; k < 8; k++) c->p[k] = (short)vals[k];
	{
		const int old_bias = (int)c->bias_c100;
		q = strstr(param, "p8b=");
		if(q) { int d = 0, bv; q += 4; bv = afl_p8_parse_int(&q, &d); if(d) c->bias_c100 = (short)bv; }
		q = strstr(param, "p8m=");
		if(q) { int d = 0, mv; q += 4; mv = afl_p8_parse_int(&q, &d); if(d) c->mods = (unsigned char)(mv & 0xFF); }
		q = strstr(param, "p8k=");
		if(q) { int d = 0, lv; q += 4; lv = afl_p8_parse_int(&q, &d); if(d) c->lock = lv ? 1U : 0U; }
		dfan_p8_cfg_sanitiza(eidx, c);
		if((int)c->bias_c100 < old_bias)
		{
			int drop = old_bias - (int)c->bias_c100;
			int car_s = 60 + ((drop > 200) ? (((drop - 200) * 30) / 100) : 0);
			if(car_s > 180) car_s = 180;
			if(car_s > (int)afl_emg_alv_car) afl_emg_alv_car = (u16)car_s;
		}
	}
	return 1;
#else
	(void)param; (void)eidx; return 0;
#endif
}

static void afl_presets_grava(void)
{
	afl_mtx_lock();
	char *buf = afl_io_scratch;
	char ln[112], xs[12], cs[12], rs[12], ts[12], bs[12], p2s[12];
	char dac[12], dar[12], dax[12], dtl[12], dbm[12], dpi[12], dp2[12], dmn[12], dmi[12], det[12], ded[12];
	const u8 d_modo = !webman_config->fanc ? 2U : ((webman_config->man_speed == FAN_AUTO) ? 3U : 1U);
	cellFsMkdir("/dev_hdd0/plugins", 0777);
	cellFsMkdir("/dev_hdd0/plugins/LOG_TEMP", 0777);
	afl_fmt_c100(dac, afl_cell_c100); afl_fmt_c100(dar, afl_rsx_c100);
	afl_fmt_c100(dax, afl_xmb_c100);  afl_fmt_c100(dtl, afl_tol_c100);
	afl_fmt_c10 (dbm, afl_boost_max_c100);
	afl_fmt_c10 (dpi, (afl_piso_c100 >= AFL_PISO_MIN_C100 && afl_piso_c100 <= AFL_PISO_MAX_C100) ? afl_piso_c100 : AFL_PISO_DEF_C100);
	afl_fmt_c10 (dp2, (afl_ps2_c100 >= AFL_PS2_MIN_C100) ? afl_ps2_c100 : afl_ps2_calc_c100());
	afl_fmt_c10 (dmn, (afl_man_c100 >= AFL_MAN_MIN_C100 && afl_man_c100 <= AFL_MAN_MAX_C100) ? afl_man_c100 : (u16)webman_config->man_rate * 100U);
	afl_fmt_c10 (dmi, (afl_man_ig_c100 <= AFL_MAN_IG_MAX_C100) ? afl_man_ig_c100 : (u16)webman_config->man_ingame * 100U);
	afl_emerg_sanitiza_cfg();
	afl_fmt_c100(det, afl_emerg_temp_c100);
	afl_fmt_c100(ded, afl_emerg_desl_c100);
	int pos = snprintf(buf, sizeof(afl_io_scratch),
		"# AUTOFAN_PRESETS.txt - Presets e Configuracao Dtools AutoFan (ps3-DTOOLS Lite r18)\r\n"
#if DFAN_EMBED_PRESETS_N > 0 || DFAN_HAS_EMBED_DEFAULTS > 0
		"# embed_sha=" DFAN_EMBED_PRESETS_SHA "\r\n"
#endif
		"# @DEF owner=%u;modo=%u;engine_nome=%s;alvo_xmb=%s;alvo_cell=%s;alvo_rsx=%s;tol=%s;boost_max=%s\r\n"
		"# @DEF piso_modo=%u;piso_pct=%s;alvo_var=%u;ps2_modo=%u;ps2_fan=%s;kiss_purge=%u;purge_jogo_s=%u;purge_xmb_s=%u;gravar_logs=%u\r\n"
#ifdef OVERCLOCKING
		"# @DEF manual_pct=%s;manual_ingame=%s;clock_por_jogo=%u;gpu_xmb=%u;vram_xmb=%u;gpu_jogo=%u;vram_jogo=%u\r\n"
#else
		"# @DEF manual_pct=%s;manual_ingame=%s;clock_por_jogo=0;gpu_xmb=400;vram_xmb=500;gpu_jogo=450;vram_jogo=700\r\n"
#endif
		"# @DEF emerg_nome=%s;emerg_temp=%s;emerg_desl=%s;emerg_teste=%u;emerg_atuar=%u;emerg_desl_en=%u\r\n"
		"# nome;xmb;cell;rsx;tol;boost;ps2;ps2_man;padrao;purge_jogo;purge_xmb\r\n",
		1U, (unsigned)d_modo, dfan_engine_nome((int)afl_engine_idx), dax, dac, dar, dtl, dbm,
		(unsigned)afl_piso_modo, dpi, (unsigned)(afl_alvo_var ? 1 : 0), (unsigned)afl_ps2_modo, dp2,
		(unsigned)(afl_kiss_purge ? 1 : 0), (unsigned)afl_purge_jogo_s, (unsigned)afl_purge_xmb_s, (unsigned)(afl_gravar_logs ? 1 : 0),
#ifdef OVERCLOCKING
		dmn, dmi, (unsigned)(webman_config->fa2_clkj ? 1 : 0),
		(unsigned)(50 * (int)webman_config->gpu_core),  (unsigned)(25 * (int)webman_config->gpu_vram),
		(unsigned)(50 * (int)webman_config->gpu2_core), (unsigned)(25 * (int)webman_config->gpu2_vram),
#else
		dmn, dmi,
#endif
		dfan_emerg_nome((int)afl_emerg_idx), det, ded,
		(unsigned)(afl_emerg_teste ? 1 : 0), (unsigned)(afl_emerg_atuar ? 1 : 0), (unsigned)(afl_emerg_desl_en ? 1 : 0)
	);
	if(pos < 0) pos = 0;
	for(u8 i = 0; i < afl_presets_n && pos < (int)sizeof(afl_io_scratch) - 96; i++)
	{
		const afl_preset_t *pr = &afl_presets[i];
		afl_fmt_c100(xs, pr->xmb_c100);
		afl_fmt_c100(cs, pr->cell_c100);
		afl_fmt_c100(rs, pr->rsx_c100);
		afl_fmt_c100(ts, pr->tol_c100);
		afl_fmt_c10 (bs, pr->boost_c100);
		afl_fmt_c10 (p2s, pr->ps2_manual ? pr->ps2_c100 : 0U);
		int n = snprintf(ln, sizeof(ln), "%s;%s;%s;%s;%s;%s;%s;%u;%u;%u;%u\r\n",
			pr->nome, xs, cs, rs, ts, bs, p2s,
			(unsigned)(pr->ps2_manual ? 1 : 0), (unsigned)(pr->padrao ? 1 : 0),
			(unsigned)pr->purge_jogo_s, (unsigned)pr->purge_xmb_s);
		if(n > 0 && pos + n < (int)sizeof(afl_io_scratch))
		{
			memcpy(buf + pos, ln, (size_t)n);
			pos += n;
			buf[pos] = 0;
		}
	}
#if DFAN_HAS_P8 > 0
	for(int ei = 0; ei < dfan_engine_count() && pos < (int)sizeof(afl_io_scratch) - 112; ei++)
	{
		if(!dfan_engine_is_p8(ei)) continue;
		const dfan_p8_cfg_t *pc = dfan_p8_cfg_get(ei);
		if(!pc) continue;
		int n = snprintf(ln, sizeof(ln), "# @P8CFG %s=%i,%i,%i,%i,%i,%i,%i,%i;%i;0x%02X;%u\r\n",
			dfan_engine_nome(ei),
			(int)pc->p[0], (int)pc->p[1], (int)pc->p[2], (int)pc->p[3],
			(int)pc->p[4], (int)pc->p[5], (int)pc->p[6], (int)pc->p[7],
			(int)pc->bias_c100, (unsigned)pc->mods, (unsigned)(pc->lock ? 1U : 0U));
		if(n > 0 && n < (int)sizeof(ln) && pos + n < (int)sizeof(afl_io_scratch))
		{
			memcpy(buf + pos, ln, (size_t)n);
			pos += n;
			buf[pos] = 0;
		}
	}
#if defined(DFAN_EMBED_P8_PRESETS_N) && DFAN_EMBED_P8_PRESETS_N > 0
	{
		static const char p8_hdr[] = "\r\n# Embedded P8 presets (# @P8 ENG;NAME;p0,p1,p2,p3,p4,p5,p6,p7;bias_C;mods_hex)\r\n";
		int hl = (int)(sizeof(p8_hdr) - 1U);
		if(pos + hl < (int)sizeof(afl_io_scratch))
		{
			memcpy(buf + pos, p8_hdr, (size_t)hl);
			pos += hl;
			buf[pos] = 0;
		}
		for(int qi = 0; qi < DFAN_EMBED_P8_PRESETS_N && pos < (int)sizeof(afl_io_scratch) - 112; qi++)
		{
			const dfan_embed_p8_preset_t *ep8 = &dfan_embed_p8_presets[qi];
			int bv = (int)ep8->bias_c100;
			int ba = (bv < 0) ? -bv : bv;
			int n = snprintf(ln, sizeof(ln), "# @P8 %s;%s;%i,%i,%i,%i,%i,%i,%i,%i;%s%u.%02u;0x%02X\r\n",
				ep8->engine, ep8->nome,
				(int)ep8->p[0], (int)ep8->p[1], (int)ep8->p[2], (int)ep8->p[3],
				(int)ep8->p[4], (int)ep8->p[5], (int)ep8->p[6], (int)ep8->p[7],
				(bv < 0) ? "-" : "", (unsigned)(ba / 100), (unsigned)(ba % 100),
				(unsigned)ep8->mods);
			if(n > 0 && n < (int)sizeof(ln) && pos + n < (int)sizeof(afl_io_scratch))
			{
				memcpy(buf + pos, ln, (size_t)n);
				pos += n;
				buf[pos] = 0;
			}
		}
	}
#endif
#endif
	save_file(AFL_PRESETS_ARQ, buf, SAVE_ALL);
	afl_mtx_unlock();
}

static void afl_presets_fabrica(u8 gravar)
{
	afl_presets_n = 0;
#if DFAN_EMBED_PRESETS_N > 0
	for(int k = 0; k < DFAN_EMBED_PRESETS_N && afl_presets_n < AFL_MAX_PRESETS; k++)
	{
		const dfan_embed_preset_t *ep = &dfan_embed_presets[k];
		afl_preset_t *pr = &afl_presets[afl_presets_n];
		afl_preset_calc_nome(pr->nome, (u16)ep->xmb_c100, (u16)ep->cell_c100, (u16)ep->rsx_c100, NULL, NULL);
		pr->xmb_c100     = (u16)ep->xmb_c100;
		pr->cell_c100    = (u16)ep->cell_c100;
		pr->rsx_c100     = (u16)ep->rsx_c100;
		pr->tol_c100     = (u16)ep->tol_c100;
		pr->boost_c100   = (u16)ep->boost_c100;
		pr->ps2_c100     = (u16)ep->ps2_c100;
		pr->ps2_manual   = (u8)ep->ps2_manual;
		pr->padrao       = (u8)ep->padrao;
		pr->purge_jogo_s = (u16)ep->purge_jogo_s;
		pr->purge_xmb_s  = (u16)ep->purge_xmb_s;
		afl_presets_n++;
	}
#else
	for(u8 k = 1; k <= 2; k++)
	{
		afl_preset_t *pr = &afl_presets[afl_presets_n];
		u16 x = 0, c = 0, r = 0, b = 0;
		afl_ui_perfil_alvos(k, &x, &c, &r, &b);
		afl_preset_calc_nome(pr->nome, x, c, r, NULL, NULL);
		pr->xmb_c100   = x;
		pr->cell_c100  = c;
		pr->rsx_c100   = r;
		pr->tol_c100   = AFL_TOL_PADRAO_C100;
		pr->boost_c100 = b;
		pr->ps2_c100   = 0;
		pr->ps2_manual   = 0;
		pr->padrao       = (k == 2) ? 1 : 0;
		pr->purge_jogo_s = AFL_PURGE_JOGO_DEF_S;
		pr->purge_xmb_s  = AFL_PURGE_XMB_DEF_S;
		afl_presets_n++;
	}
#endif
	afl_presets_ordena();
	afl_presets_ok = 1;
	afl_perfil_ui  = (u8)(afl_presets_padrao_idx() + 1);
	if(gravar) afl_presets_grava();
}

static void afl_presets_carrega(u8 forcar_fabrica)
{
	if(forcar_fabrica || !file_exists(AFL_PRESETS_ARQ))
	{
		afl_presets_fabrica(1);
		return;
	}
	afl_mtx_lock();
	char *buf = afl_io_scratch;
	_memset(buf, sizeof(afl_io_scratch));
	if(read_file(AFL_PRESETS_ARQ, buf, sizeof(afl_io_scratch) - 1, 0) <= 0)
	{
		afl_presets_fabrica(1);
		afl_mtx_unlock();
		return;
	}
#if DFAN_EMBED_PRESETS_N > 0 || DFAN_HAS_EMBED_DEFAULTS > 0
	/* Se este .sprx foi compilado com AUTOFAN_PRESETS.txt em engines/, aplica na 1a execucao e preserva edicoes seguintes */
	if(!strstr(buf, "# embed_sha=" DFAN_EMBED_PRESETS_SHA))
	{
		afl_embed_def_aplicar = 1;
		afl_presets_fabrica(0);
		afl_mtx_unlock();
		return;
	}
#endif
	afl_presets_n = 0;
	const char *p = buf;
	while(*p)
	{
		while(*p == '\r' || *p == '\n' || *p == ' ' || *p == '\t') p++;
		if(!*p) break;
		const char *eol = p;
		while(*eol && *eol != '\r' && *eol != '\n') eol++;
		if(*p != '#')
		{
			const char *tok[11];
			int nt = 0;
			const char *q = p;
			tok[nt++] = q;
			while(q < eol && nt < 11)
			{
				if(*q == ';') tok[nt++] = q + 1;
				q++;
			}
			if(nt >= 5)
			{
				u16 x  = afl_parse_c100_str(tok[1], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0);
				u16 c  = afl_parse_c100_str(tok[2], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0);
				u16 r  = afl_parse_c100_str(tok[3], AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, 0);
				u16 tl = afl_parse_c100_str(tok[4], AFL_TOL_MIN_C100,  AFL_TOL_MAX_C100,  AFL_TOL_PADRAO_C100);
				if(x >= AFL_ALVO_MIN_C100 && c >= AFL_ALVO_MIN_C100 && r >= AFL_ALVO_MIN_C100)
				{
					u16 b  = (nt >= 6) ? afl_parse_c100_str(tok[5], AFL_BOOST_MAX_ROT_MIN_C100, AFL_BOOST_MAX_ROT_MAX_C100, AFL_BOOST_MAX_ROT_DEF_C100) : AFL_BOOST_MAX_ROT_DEF_C100;
					b = ((b + 5U) / 10U) * 10U;
					u8  pm = (nt >= 8 && tok[7][0] == '1') ? 1 : 0;
					u16 p2 = (pm && nt >= 7) ? (((afl_parse_c100_str(tok[6], AFL_PS2_MIN_C100, AFL_PS2_MAX_C100, AFL_PS2_MIN_C100) + 5U) / 10U) * 10U) : 0U;
					u8  pd = (nt >= 9 && tok[8][0] == '1') ? 1 : 0;
					u16 pj = (nt >= 10) ? afl_parse_u16_str(tok[9],  0U, AFL_PURGE_MAX_S, AFL_PURGE_JOGO_DEF_S) : AFL_PURGE_JOGO_DEF_S;
					u16 px = (nt >= 11) ? afl_parse_u16_str(tok[10], 0U, AFL_PURGE_MAX_S, AFL_PURGE_XMB_DEF_S)  : AFL_PURGE_XMB_DEF_S;
					char nm[16];
					afl_preset_calc_nome(nm, x, c, r, NULL, NULL);
					int idx = afl_presets_busca_nome(nm);
					if(idx < 0 && afl_presets_n < AFL_MAX_PRESETS) idx = (int)afl_presets_n++;
					if(idx >= 0)
					{
						strcopy(afl_presets[idx].nome, nm);
						afl_presets[idx].xmb_c100     = x;
						afl_presets[idx].cell_c100    = c;
						afl_presets[idx].rsx_c100     = r;
						afl_presets[idx].tol_c100     = tl;
						afl_presets[idx].boost_c100   = b;
						afl_presets[idx].ps2_c100     = p2;
						afl_presets[idx].ps2_manual   = pm;
						afl_presets[idx].padrao       = pd;
						afl_presets[idx].purge_jogo_s = pj;
						afl_presets[idx].purge_xmb_s  = px;
					}
				}
			}
		}
		p = eol;
	}
	if(afl_presets_n == 0)
	{
		afl_presets_fabrica(1);
		afl_mtx_unlock();
		return;
	}
	afl_presets_ordena();
	{
		int pd_i = -1;
		for(u8 i = 0; i < afl_presets_n; i++)
		{
			if(afl_presets[i].padrao)
			{
				if(pd_i < 0) pd_i = (int)i;
				else afl_presets[i].padrao = 0;
			}
		}
		if(pd_i < 0)
		{
			pd_i = afl_presets_busca_nome("P65+7");
			if(pd_i < 0) pd_i = (int)afl_presets_n - 1;
			afl_presets[pd_i].padrao = 1;
		}
		afl_perfil_ui = (u8)(pd_i + 1);
	}
	afl_presets_ok = 1;
	afl_mtx_unlock();
}

static int afl_presets_upsert(u16 xmb, u16 cell, u16 rsx, u16 tol, u16 boost, u16 ps2, u8 ps2_man, u16 pj_s, u16 px_s, u8 gravar)
{
	if(!afl_presets_ok) afl_presets_carrega(0);
	char nm[16];
	afl_preset_calc_nome(nm, xmb, cell, rsx, NULL, NULL);
	int idx = afl_presets_busca_nome(nm);
	if(idx < 0)
	{
		if(afl_presets_n >= AFL_MAX_PRESETS) return -1;
		idx = (int)afl_presets_n++;
	}
	for(u8 i = 0; i < afl_presets_n; i++) afl_presets[i].padrao = 0;
	strcopy(afl_presets[idx].nome, nm);
	afl_presets[idx].xmb_c100   = xmb;
	afl_presets[idx].cell_c100  = cell;
	afl_presets[idx].rsx_c100   = rsx;
	afl_presets[idx].tol_c100   = tol;
	afl_presets[idx].boost_c100 = ((boost + 5U) / 10U) * 10U;
	afl_presets[idx].ps2_manual = ps2_man ? 1 : 0;
	afl_presets[idx].ps2_c100     = ps2_man ? (((ps2 + 5U) / 10U) * 10U) : 0U;
	afl_presets[idx].padrao       = 1;
	afl_presets[idx].purge_jogo_s = (pj_s <= AFL_PURGE_MAX_S) ? pj_s : AFL_PURGE_MAX_S;
	afl_presets[idx].purge_xmb_s  = (px_s <= AFL_PURGE_MAX_S) ? px_s : AFL_PURGE_MAX_S;
	afl_presets_ordena();
	idx = afl_presets_busca_nome(nm);
	if(idx < 0) idx = afl_presets_padrao_idx();
	afl_perfil_ui = (u8)(idx + 1);
	if(gravar) afl_presets_grava();
	return idx;
}

static int afl_presets_excluir(int idx, u8 gravar)
{
	if(!afl_presets_ok) afl_presets_carrega(0);
	if(afl_presets_n <= 1 || idx < 0 || idx >= (int)afl_presets_n) return -1;
	const u8 era_pd = afl_presets[idx].padrao;
	for(int i = idx; i < (int)afl_presets_n - 1; i++) afl_presets[i] = afl_presets[i + 1];
	afl_presets_n--;
	int pd_i = -1;
	for(u8 i = 0; i < afl_presets_n; i++) if(afl_presets[i].padrao) { pd_i = (int)i; break; }
	if(era_pd || pd_i < 0)
	{
		for(u8 i = 0; i < afl_presets_n; i++) afl_presets[i].padrao = 0;
		pd_i = (idx < (int)afl_presets_n) ? idx : ((int)afl_presets_n - 1);
		afl_presets[pd_i].padrao = 1;
	}
	afl_perfil_ui = (u8)(pd_i + 1);
	if(gravar) afl_presets_grava();
	return pd_i;
}

static u8 afl_ui_perfil_detecta(void)
{
	if(!afl_presets_ok) afl_presets_carrega(0);
	const u16 bm_1d = ((afl_boost_max_c100 + 5U) / 10U) * 10U;
	const u16 p2_1d = ((afl_ps2_c100 + 5U) / 10U) * 10U;
	for(u8 i = 0; i < afl_presets_n; i++)
	{
		const afl_preset_t *pr = &afl_presets[i];
		const int db = (int)bm_1d - (int)pr->boost_c100;
		const int dp = (int)p2_1d - (int)pr->ps2_c100;
		if(afl_xmb_c100 == pr->xmb_c100 && afl_cell_c100 == pr->cell_c100 && afl_rsx_c100 == pr->rsx_c100 && afl_tol_c100 == pr->tol_c100
		   && (afl_ps2_manual ? 1 : 0) == (pr->ps2_manual ? 1 : 0)
		   && (!afl_ps2_manual || (dp >= -10 && dp <= 10))
		   && (!dfan_engine_tem_boost((int)afl_engine_idx) || (db >= -10 && db <= 10))
		   && (!dfan_engine_tem_purge((int)afl_engine_idx) || (afl_purge_jogo_s == pr->purge_jogo_s && afl_purge_xmb_s == pr->purge_xmb_s)))
			return (u8)(i + 1);
	}
	return (u8)(afl_presets_padrao_idx() + 1);
}

static void afl_ui_ps2_fatores_int(int *k100, int *f100)
{
	double kp = 1.05, flt = 1.00;
	afl_ps2_fatores_hw(&kp, &flt);
	if(k100) *k100 = (int)(kp * 100.0 + 0.5);
	if(f100) *f100 = (int)(flt * 100.0 + 0.5);
}

// ---------------------------------------------------------------------------- LOG_TEMP (bufferizado em RAM, esquema v2)
static void afl_log_arquiva(void);
static void afl_log_cabecalho(const char *motivo);

static int afl_arq_append(const char *arq, const char *txt, u8 sincroniza)   // acrescenta o texto como esta (o APPEND_TEXT do webMAN poe outra quebra)
{
	int fd, ok = 0;
	if(cellFsOpen(arq, CELL_FS_O_CREAT | CELL_FS_O_WRONLY | CELL_FS_O_APPEND, &fd, NULL, 0) == CELL_FS_SUCCEEDED)
	{
		u64 nw = 0; const u64 n = strlen(txt);
		ok = (cellFsWrite(fd, txt, n, &nw) == CELL_FS_SUCCEEDED) && (nw == n);
		if(sincroniza) cellFsFsync(fd);
		cellFsClose(fd);
	}
	return ok;
}

static void afl_log_zera_ram(void);
static void afl_log_tamanho(void)
{
	if(!afl_log_ativo()) return;
	if(file_size(AFL_LOG) > AFL_LOG_MAX) { afl_log_arquiva(); afl_log_cabecalho("continuacao (2 MB)"); }
}

static void afl_v3_grava_pend(void);
static u8 afl_v3_tem_pend(void);
static void afl_log_buf_flush(u8 sincroniza);
static void afl_log_flush(u8 sincroniza)   // grava a linha pendente e as linhas acumuladas em RAM (antes de eventos)
{
	if(!afl_log_ativo()) { afl_log_zera_ram(); return; }
	if(afl_v3_tem_pend()) afl_v3_grava_pend();
	afl_log_buf_flush(sincroniza);
}

static void afl_log_buf_flush(u8 sincroniza)   // grava linhas acumuladas em RAM no disco sem recursao
{
	if(!afl_log_ativo()) { afl_log_zera_ram(); return; }
	if(!afl_lbuf_len) return;
	afl_lbuf[afl_lbuf_len] = 0;
	afl_arq_append(AFL_LOG, afl_lbuf, sincroniza);
	afl_lbuf_len = 0; afl_lbuf_n = 0; afl_lbuf[0] = 0;
	afl_log_tamanho();
}

static void afl_log_append(const char *txt, u8 sincroniza)
{
	if(!afl_log_ativo()) return;
	afl_log_flush(0);   // garante ordem cronologica antes de eventos/cabecalhos
	afl_arq_append(AFL_LOG, txt, sincroniza);
}

static void afl_log_buf_add(const char *ln)
{
	if(!afl_log_ativo()) return;
	const u16 n = (u16)strlen(ln);
	if((u32)afl_lbuf_len + (u32)n >= (u32)sizeof(afl_lbuf) - 1) afl_log_buf_flush(0);
	if(n >= (u16)sizeof(afl_lbuf) - 1) { afl_arq_append(AFL_LOG, ln, 0); afl_log_tamanho(); return; }
	memcpy(afl_lbuf + afl_lbuf_len, ln, n);
	afl_lbuf_len += n; afl_lbuf[afl_lbuf_len] = 0;
	if(++afl_lbuf_n >= AFL_LOG_FLUSH) afl_log_buf_flush(0);
}

// ---------------------------------------------------------------------------- LOG v3 (compacto)
// Cada linha tem as 44 colunas do v2. Campo vazio = igual ao da linha anterior. Linha igual a anterior em tudo
// (fora data, hora, ligado, passada e dt_ms) nao e gravada de novo: soma na anterior, que guarda o total em dt_ms
// como "ms=N" (N passadas iguais). passada e ligado so aparecem nas linhas completas (apos o cabecalho e a cada 60).
static char afl_v3_ult[AFL_V3_NC][AFL_V3_CAMPO];    // campos da ultima linha gravada (base da compactacao)
static char afl_v3_pend[AFL_V3_NC][AFL_V3_CAMPO];   // campos da linha pendente (ainda pode somar passadas iguais)
static u8   afl_v3_tem = 0, afl_v3_chave = 1;
static u16  afl_v3_rep = 0, afl_v3_nl = 0;
static u32  afl_v3_dt = 0;

static void afl_log_zera_ram(void)
{
	afl_lbuf_len = 0; afl_lbuf_n = 0; afl_lbuf[0] = 0;
	afl_v3_tem = 0; afl_v3_rep = 0; afl_v3_dt = 0; afl_v3_nl = 0; afl_v3_chave = 1;
	afl_k4 = 0;
}

static void afl_v3_campos(const char *ln, char f[AFL_V3_NC][AFL_V3_CAMPO])
{
	int c = 0, j = 0;
	for(int i = 0; c < AFL_V3_NC; i++)
	{
		const char ch = ln[i];
		if(!ch || ch == ';' || ch == '\r' || ch == '\n') { f[c][j] = 0; c++; j = 0; if(!ch || ch == '\r' || ch == '\n') break; continue; }
		if(j < AFL_V3_CAMPO - 1) f[c][j++] = ch;
	}
	for(; c < AFL_V3_NC; c++) f[c][0] = 0;
}

static void afl_v3_grava_pend(void)
{
	if(!afl_log_ativo()) { afl_log_zera_ram(); return; }
	static char out[720];
	int n = 0;
	if((u32)afl_lbuf_len + (u32)sizeof(out) >= (u32)sizeof(afl_lbuf) - 1) afl_log_buf_flush(0);   // arquivo novo antes de montar a linha
	const u8 chave = afl_v3_chave;
	for(int i = 0; i < AFL_V3_NC; i++)
	{
		const char *v = afl_v3_pend[i];
		char dt_s[24];
		if(i == 24) { if(afl_v3_rep > 1) snprintf(dt_s, sizeof(dt_s), "%u=%u", (unsigned)afl_v3_dt, (unsigned)afl_v3_rep); else snprintf(dt_s, sizeof(dt_s), "%u", (unsigned)afl_v3_dt); v = dt_s; }
		const u8 sempre = (i == 1) || (i == 24);
		const u8 so_chave = (i == 2) || (i == 23);
		const u8 escreve = chave || sempre || (!so_chave && strcmp(afl_v3_pend[i], afl_v3_ult[i]));
		if(i) out[n++] = ';';
		if(escreve) { const int k = (int)strlen(v); if(n + k < (int)sizeof(out) - 4) { memcpy(out + n, v, k); n += k; } }
	}
	out[n++] = '\r'; out[n++] = '\n'; out[n] = 0;
	memcpy(afl_v3_ult, afl_v3_pend, sizeof(afl_v3_ult));
	afl_v3_tem = 0; afl_v3_chave = 0;
	if(++afl_v3_nl >= AFL_V3_CHAVE) { afl_v3_nl = 0; afl_v3_chave = 1; }
	afl_log_buf_add(out);
}

static void afl_v3_registra(const char *ln, u32 dt_ms)
{
	if(!afl_log_ativo()) { afl_log_zera_ram(); return; }
	static char f[AFL_V3_NC][AFL_V3_CAMPO];
	afl_v3_campos(ln, f);
	if(afl_v3_tem && !afl_v3_chave && (afl_v3_dt + dt_ms < AFL_V3_SOMA_MS))
	{
		u8 igual = 1;
		for(int i = 3; i < AFL_V3_NC && igual; i++) if(i != 23 && i != 24 && strcmp(f[i], afl_v3_pend[i])) igual = 0;
		if(igual) { afl_v3_rep++; afl_v3_dt += dt_ms; return; }   // linha igual: soma na pendente
	}
	if(afl_v3_tem) afl_v3_grava_pend();
	memcpy(afl_v3_pend, f, sizeof(afl_v3_pend));
	afl_v3_rep = 1; afl_v3_dt = dt_ms; afl_v3_tem = 1;
}

static u8 afl_v3_tem_pend(void) { return afl_v3_tem; }

static void afl_ev(const char *txt)   // evento: "# AAAA-MM-DD HH:MM:SS texto"
{
	if(!afl_log_ativo()) return;
	char data[12], hora[10], linha[320]; afl_agora(data, hora);
	snprintf(linha, sizeof(linha), "# %s %s %s\r\n", data, hora, txt);
	afl_log_append(linha, 0);
}

/* --- Diagnostico acumulado AUTOFAN_DIAG.txt (Fase 2B: RAM estatica + janela segura de flush) --- */
static void afl_diag_carrega(void)
{
	afl_mtx_lock();
	if(afl_diag.carregado) { afl_mtx_unlock(); return; }
	afl_diag_init(&afl_diag);
	if(file_exists(AFL_DIAG_ARQ))
	{
		_memset(afl_io_scratch, sizeof(afl_io_scratch));
		if(read_file(AFL_DIAG_ARQ, afl_io_scratch, sizeof(afl_io_scratch) - 1, 0) > 0)
			afl_diag_parse(&afl_diag, afl_io_scratch);
	}
	afl_diag.carregado = 1;
	afl_mtx_unlock();
}

static void afl_diag_salva(u8 forcar)
{
	afl_mtx_lock();
	if(!afl_diag.carregado) afl_diag_carrega();
	const u32 up = afl_up_s();
	const int ig = (IS_INGAME && !fan_ps2_mode && !ps2_classic_mounted) ? 1 : 0;
	const int em15 = is_ingame_first_15_seconds() ? 1 : 0;
	if(!afl_diag_pode_flush(&afl_diag, (unsigned int)up, ig, em15, (int)forcar)) { afl_mtx_unlock(); return; }
	if(afl_diag_format(&afl_diag, afl_io_scratch, (int)sizeof(afl_io_scratch)) > 0)
	{
		cellFsMkdir("/dev_hdd0/plugins", DMODE);
		cellFsMkdir(AFL_DIR, DMODE);
		save_file(AFL_DIAG_ARQ, afl_io_scratch, SAVE_ALL);
		afl_diag.dirty        = 0;
		afl_diag.last_flush_s = (unsigned int)up;
	}
	afl_mtx_unlock();
}

static void afl_diag_ev(char modo, const char *alvo, const char *tipo, const char *det, u8 critico)
{
	char dt[16], hr[16];
	afl_mtx_lock();
	if(!afl_diag.carregado) afl_diag_carrega();
	afl_agora(dt, hr);
	afl_diag_add_ev(&afl_diag, dt, hr, (unsigned int)afl_up_s(), modo, alvo, tipo, det, (int)critico);
	afl_diag_salva(0);
	afl_mtx_unlock();
}

static void afl_diag_inc_now(const char *alvo, int metrica)
{
	char dt[16], hr[16], hm[20];
	afl_mtx_lock();
	if(!afl_diag.carregado) afl_diag_carrega();
	afl_agora(dt, hr);
	snprintf(hm, sizeof(hm), "%.10s %.5s", dt, hr);
	afl_diag_inc(&afl_diag, alvo, metrica, hm);
	afl_mtx_unlock();
}


static void afl_log_arquiva(void)   // LOG_TEMP.txt -> LOG_TEMP_<inicio>.txt (inicio lido da 1a linha; sem ela, a hora atual)
{
	if(!afl_log_ativo()) return;
	if(!file_exists(AFL_LOG)) return;
	char cab[160], nome[96], data[12], hora[10]; afl_agora(data, hora);
	_memset(cab, sizeof(cab)); read_file(AFL_LOG, cab, sizeof(cab) - 1, 0);
	char *p = strstr(cab, "inicio ");
	if(p && (strlen(p) >= 26) && (p[11] == '-') && (p[17] == ' ') && (p[20] == ':'))
	{ memcpy(data, p + 7, 10); data[10] = 0; memcpy(hora, p + 18, 8); hora[8] = 0; }
	hora[2] = hora[5] = '-';
	for(int k = 1; k < 10; k++)
	{
		if(k == 1) snprintf(nome, sizeof(nome), "%s/LOG_TEMP_%s_%s.txt", AFL_DIR, data, hora);
		else       snprintf(nome, sizeof(nome), "%s/LOG_TEMP_%s_%s_%i.txt", AFL_DIR, data, hora, k);
		if(!file_exists(nome)) { cellFsRename(AFL_LOG, nome); return; }
	}
	cellFsUnlink(AFL_LOG);
}

static void afl_log_cabecalho(const char *motivo)
{
	if(!afl_log_ativo()) return;
	afl_mtx_lock();
	char *linha = afl_io_scratch;
	char data[12], hora[10], dut_ln[192], pf_ln[220]; afl_agora(data, hora);
	char ac_s[12], ar_s[12], ax_s[12], tl_s[12], bm_s[12], et_s[12], ep_s[12], ed_s[12];
	afl_emerg_sanitiza_cfg();
	afl_fmt_c100(et_s, afl_emerg_temp_c100);
	afl_fmt_c100(ep_s, (u16)((afl_emerg_temp_c100 + afl_emerg_desl_c100) / 2U));
	afl_fmt_c100(ed_s, afl_emerg_desl_c100);
	sdut_resumo_txt(&DUT_REF_TABLE, dut_ln, (int)sizeof(dut_ln));
	snprintf(pf_ln, sizeof(pf_ln), "# perfil: Dtools AutoFan %s (r18 | sha=%s) | %s\r\n", dfan_engine_nome((int)afl_engine_idx), AFL_BUILD_SHA, dfan_engine_desc((int)afl_engine_idx));
	afl_fmt_c100(ac_s, afl_cell_c100);
	afl_fmt_c100(ar_s, afl_rsx_c100);
	afl_fmt_c100(ax_s, afl_xmb_c100);
	afl_fmt_c100(tl_s, afl_tol_c100);
	if(!dfan_engine_tem_boost((int)afl_engine_idx)) strcopy(bm_s, "off");
	else afl_fmt_c10(bm_s, afl_boost_max_c100);
	const char *ctrl_id   = DFAN_KISS_CTRL_ID " (" AFL_BUILD_SHA ")";
	const char *ctrl_desc = DFAN_KISS_CTRL_DESC;
	char modo_hdr[44];
	if(!webman_config->fanc) strcopy(modo_hdr, "SYSCON");
	else if(!max_temp) strcopy(modo_hdr, "Manual");
	else snprintf(modo_hdr, sizeof(modo_hdr), "AutoFan (%s)", dfan_engine_nome((int)afl_engine_idx));

	snprintf(linha, sizeof(afl_io_scratch),
		"# LOG_TEMP ps3-DTOOLS Lite v" AFL_VERSAO " (webMAN MOD " WM_VERSION ") | inicio %s %s | %s | ctrl %s\r\n"
		"# controlador: %s | id %s | build " __DATE__ " " __TIME__ " | log_schema v%i (47 cols, amostra %is, flush %is; v3: campo vazio = igual a linha anterior, sb_c col 45 gravada so quando altera a cada ~12 s, dt_ms ms=N = N passadas iguais somadas)\r\n"
		"# %s\r\n"
		"%s"
		"# config: alvo_cell %s | alvo_rsx %s | alvo_xmb %s | tolerancia %s | fan %i%%-%i%% | boost_max %s%s | purge %s | emerg %s (%s/%s/%s C%s) | "
		"clock_por_jogo %i | clock xmb %i/%i jogo %i/%i MHz (0 = default) | modo %s\r\n"
		"data;hora;ligado;app;modo;cpu;rsx;fan;pwm;emerg;lido;cell_c;rsx_c;alvo_cell;alvo_rsx;tol;pwm4;mot4;curva_fase;curva_gl;"
		"carga_x10;carga_eq_x10;carga_cl;"
		"passada;dt_ms;raw_cell;raw_rsx;fan_reg;pwm_req;pwm_pct;alv_eff;erro_c;r60_c;r60_r;vslow_c;vslow_r;ema_c;ema_r;"
		"maq_est;maq_dir;maq_conf;maq_pisos;maq_cnt;maq_flg;sb_c;fan_delta;soak_pct\r\n",
		data, hora, motivo, ctrl_id,
		ctrl_desc, ctrl_id,
		AFL_LOG_SCHEMA, AFL_LOG_CADA * 3 / AFL_TK, AFL_LOG_FLUSH * 3 / AFL_TK,
		dut_ln,
		pf_ln,
		ac_s, ar_s, ax_s, tl_s,
		webman_config->minfan, webman_config->maxfan,
		bm_s, dfan_engine_tem_boost((int)afl_engine_idx) ? "%" : "",
		(dfan_engine_tem_purge((int)afl_engine_idx) && afl_kiss_purge) ? "on" : "off",
		dfan_emerg_nome((int)afl_emerg_idx), et_s, ep_s, ed_s, afl_emerg_teste ? " TESTE" : "", webman_config->fa2_clkj,
		50 * webman_config->gpu_core, 25 * webman_config->gpu_vram, 50 * webman_config->gpu2_core, 25 * webman_config->gpu2_vram,
		modo_hdr);
	afl_log_append(linha, 0);
	afl_mtx_unlock();
	afl_v3_chave = 1; afl_v3_nl = 0;   // primeira linha depois do cabecalho: completa
}

// ---------------------------------------------------------------------------- curva gravada
static int afl_num(const char **pp, double *v)   // numero com sinal e decimais; 1 = leu
{
	const char *p = *pp; int neg = 0, dig = 0; double x = 0, d = 0.1;
	while(*p == ' ') p++;
	if(*p == '-') { neg = 1; p++; } else if(*p == '+') p++;
	while(*p >= '0' && *p <= '9') { x = x * 10 + (*p - '0'); p++; dig++; }
	if(*p == '.') { p++; while(*p >= '0' && *p <= '9') { x += (*p - '0') * d; d /= 10; p++; dig++; } }
	if(!dig) return 0;
	*v = neg ? -x : x; *pp = p; return 1;
}

static int afl_pf_campo(const char *buf, const char *chave, double *out)
{
	const char *p = strstr(buf, chave);
	if(!p) return 0;
	p += strlen(chave);
	return afl_num(&p, out);
}

static void afl_perfil_le_dados(void)
{
	afl_pf_orig = 0;
	(void)afl_pf_campo;
}

static void afl_perfil_grava(void)
{
	afl_pf_t = 0;
	(void)afl_perfil_grava;
}

// ---------------------------------------------------------------------------- leitura com a fracao
static int afl_le(u32 dev, double *t, u32 *raw)   // 1 = leitura valida
{
	u32 v = 0;
	system_call_2(SC_GET_TEMPERATURE, (u64)dev, (u64)(u32)&v);
	double x = (double)(v >> 24) + (double)((v >> 16) & 0xFF) / 256.0;
	if((x < 5.0) || (x > 120.0)) return 0;
	*t = x; *raw = v; return 1;
}

static void afl_leitura(double *t1, double *t2)   // com a carencia de cada sensor
{
	double a, b; u32 ra, rb;
	const int ok1 = afl_le(0, &a, &ra), ok2 = afl_le(1, &b, &rb);
	afl_ok1 = (u8)ok1; afl_ok2 = (u8)ok2;
	if(ok1) { afl_t1 = a; afl_raw1 = ra; afl_f1 = 0; } else if(afl_f1 < 60000) afl_f1++;
	if(ok2) { afl_t2 = b; afl_raw2 = rb; afl_f2 = 0; } else if(afl_f2 < 60000) afl_f2++;
	*t1 = afl_t1; *t2 = afl_t2;
	if(!ok1 && afl_f1 > AFL_CARENCIA && ok2) *t1 = afl_t2;          // passou a carencia: a leitura do outro
	if(!ok2 && afl_f2 > AFL_CARENCIA && ok1) *t2 = afl_t1;
	/* V11: afl_sem = 0 (OK), 1 (1 sensor alem da carencia), 2 (ambos sensores falharam) */
	const u8 f1_out = (afl_f1 > AFL_CARENCIA) ? 1 : 0;
	const u8 f2_out = (afl_f2 > AFL_CARENCIA) ? 1 : 0;
	const u8 sem = ((f1_out && f2_out) || (!afl_raw1 && !afl_raw2 && !ok1 && !ok2)) ? 2 : ((f1_out || f2_out) ? 1 : 0);
	if(sem && !afl_sem) afl_emerg_log = 1;
	if(!sem && afl_sem) { if(afl_log_ativo()) afl_ev("SENSORES: leitura voltou ao normal"); afl_sem_av = 0; }
	afl_sem = sem;
}

static void afl_sb_atualiza(u8 ig, u8 p2)
{
#if !AFL_SB_ENABLE
	/* Camada 5 / G5.4 (GOV-022): leitura SB (syscall 383 zona 0x14) desativada em compilacao. */
	(void)ig; (void)p2; (void)afl_soak_atualiza;
	if(afl_sb_ok == 0)
	{
		afl_sb_ok    = -1;
		afl_sb_c100  = 0;
		afl_sb_raw   = 0;
		afl_soak_invalida(&afl_soak);
		afl_soak_pct = -1;
	}
	return;
#else
	/* Leitura leve da Southbridge (syscall 383 zona 0x14) a cada ~12 s:
	   apenas na XMB ou em jogo APOS a faixa critica de 15 s (nunca em modo PS2; 0 impacto no DFan) */
	if(afl_sb_ok < 0 || p2 || is_mounting || refreshing_xml || copy_in_progress || is_ingame_first_15_seconds()) return;
	if(ig && afl_cena_n <= AFL_P(5)) return;
	if(afl_sb_ok > 0 && (++afl_sb_cnt < AFL_SB_CADA)) return;
	afl_sb_cnt = 0;

	u32 v = 0;
	int rc = -1;
	{ system_call_2(SC_GET_TEMPERATURE, (u64)AFL_SB_DEV, (u64)(u32)&v); rc = (int)p1; }
	double x = (double)(v >> 24) + (double)((v >> 16) & 0xFF) / 256.0;
	if(rc == 0 && x >= 5.0 && x <= 120.0)
	{
		const u32 ti = (v >> 24) & 0xFFU;
		const u32 tf = (v >> 16) & 0xFFU;
		afl_sb_raw  = v;
		afl_sb_c100 = (u16)(ti * 100U + ((tf * 100U + 128U) >> 8));
		afl_soak_atualiza(&afl_soak, x);
		afl_soak_pct = (s16)afl_soak.soak_pct;
		afl_sb_err  = 0;
		if(afl_sb_ok == 0)
		{
			afl_sb_ok = 1;
			if(afl_log_ativo())
			{
				char sbs[24], evs[128]; afl_raw_txt(sbs, v);
				#if DFAN_TCHASSI
				snprintf(evs, sizeof(evs), "SB: zona 0x14 ativa (syscall 383): %s C | T_chassi dinamico ativo | leitura ~12 s", sbs);
#else
				snprintf(evs, sizeof(evs), "SB: zona 0x14 ativa (syscall 383): %s C | leitura a cada ~12 s (XMB / pos-15 s jogo)", sbs);
#endif
				afl_ev(evs);
			}
		}
	}
	else
	{
		if(afl_sb_ok == 0 || ++afl_sb_err >= 3)
		{
			afl_sb_ok   = -1;
			afl_sb_c100 = 0;
			afl_sb_raw  = 0;
			afl_soak_invalida(&afl_soak);
			afl_soak_pct = -1;
			if(afl_log_ativo()) afl_ev("SB: zona 0x14 indisponivel neste console - desativada nesta sessao");
			afl_diag_inc_now("BASE", AFL_DM_SB_ERR);
			afl_diag_ev('-', "BASE", "SB_ERR", "zona 0x14 indisponivel/3 erros (fallback ativo)", 1);
		}
	}
#endif
}

// ---------------------------------------------------------------------------- carga (so para o LOG)
static void afl_carga(double trsx, int pwm)
{
	const double f = (double)pwm * 100.0 / 255.0, g = 45.6 / (12.6 + f);
	if(afl_tsr_n == 0) afl_ts = trsx; else afl_ts += (trsx - afl_ts) * 3.0 / 25.0;
	afl_tsr[afl_tsr_i] = afl_ts; afl_tsr_i = (afl_tsr_i + 1) & 7; if(afl_tsr_n < 8) afl_tsr_n++;
	afl_pdin = -1.0;
	if(afl_tsr_n >= 8) { const double dtdt = (afl_ts - afl_tsr[afl_tsr_i]) / 21.0; afl_pdin = ((afl_ts - 25.0) + 210.0 * dtdt) / g; }
	// equilibrio: 120 s (40 passadas) com a RSX suavizada dentro de 0,5 C e o fan dentro de 3 PWM (senao a janela recomeca)
	if(!afl_eq_n) { afl_eq_min = afl_eq_max = afl_ts; afl_eq_fmin = afl_eq_fmax = (u8)pwm; afl_eq_n = 1; return; }
	const double mn = (afl_ts < afl_eq_min) ? afl_ts : afl_eq_min, mx = (afl_ts > afl_eq_max) ? afl_ts : afl_eq_max;
	const int fmn = (pwm < afl_eq_fmin) ? pwm : afl_eq_fmin, fmx = (pwm > afl_eq_fmax) ? pwm : afl_eq_fmax;
	if((mx - mn > 0.5) || (fmx - fmn > 3)) { afl_eq_min = afl_eq_max = afl_ts; afl_eq_fmin = afl_eq_fmax = (u8)pwm; afl_eq_n = 1; return; }
	afl_eq_min = mn; afl_eq_max = mx; afl_eq_fmin = (u8)fmn; afl_eq_fmax = (u8)fmx;
	if(afl_eq_n < 255) afl_eq_n++;
	if(afl_eq_n >= 40) afl_peq = (afl_ts - 25.0) / g;
}

// ---------------------------------------------------------------------------- clock por jogo (AUTOFAN_CLOCKS.txt)
#ifdef OVERCLOCKING
#define AFL_CLK_HDR "# AUTOFAN_CLOCKS.txt - clock RSX/VRAM por jogo (ps3-DTOOLS Lite v" AFL_VERSAO ", checkbox Clock por jogo). Pode editar.\r\n" \
                    "# c.CODIGO=rsx;vram;nome | rsx 300-1200 MHz (multiplo de 50), vram 300-1200 MHz (multiplo de 25) | c.PS1 e c.PS2: perfil unico\r\n" \
                    "# Codigo repetido: vale a primeira linha. Jogo novo: o programa acrescenta a linha no fim com o clock em uso.\r\n"

static int afl_clk_ok(int r, int v) { return (r >= 300) && (r <= 1200) && !(r % 50) && (v >= 300) && (v <= 1200) && !(v % 25); }

static u8 afl_clk_ini = 0;
static void afl_clk_inicializa(void)
{
	if(afl_clk_ini) return;
	afl_clk_ini = 1;
	cellFsMkdir("/dev_hdd0/plugins", DMODE);
	cellFsMkdir(AFL_DIR, DMODE);
#if DFAN_HAS_EMBED_CLOCKS > 0
	{
		u8 precisa_embed = !file_exists(AFL_CLOCKS) ? 1 : 0;
		if(!precisa_embed)
		{
			char hdr[256]; _memset(hdr, sizeof(hdr));
			if(read_file(AFL_CLOCKS, hdr, sizeof(hdr) - 1, 0) > 0)
			{
				if(!strstr(hdr, "# embed_sha=" DFAN_EMBED_CLOCKS_SHA)) precisa_embed = 1;
			}
			else precisa_embed = 1;
		}
		if(precisa_embed)
		{
			char hdr_e[512];
			snprintf(hdr_e, sizeof(hdr_e), AFL_CLK_HDR "# embed_sha=" DFAN_EMBED_CLOCKS_SHA "\r\n");
			if(save_file(AFL_CLOCKS, hdr_e, SAVE_ALL) == CELL_FS_SUCCEEDED)
			{
				for(int i = 0; i < DFAN_EMBED_CLOCKS_N; i++)
				{
					char ln[192];
					snprintf(ln, sizeof(ln), "%s\r\n", dfan_embed_clocks[i]);
					afl_arq_append(AFL_CLOCKS, ln, 0);
				}
			}
			return;
		}
	}
#endif
	/* Migracao unica nao-destrutiva: copia /dev_hdd0/plugins/AUTOFAN_CLOCKS.txt -> LOG_TEMP/AUTOFAN_CLOCKS.txt */
	if(!file_exists(AFL_CLOCKS) && file_exists(AFL_CLOCKS_LEGADO))
	{
		int fdi, fdo;
		if(cellFsOpen(AFL_CLOCKS_LEGADO, CELL_FS_O_RDONLY, &fdi, NULL, 0) == CELL_FS_SUCCEEDED)
		{
			if(cellFsOpen(AFL_CLOCKS, CELL_FS_O_WRONLY | CELL_FS_O_CREAT | CELL_FS_O_TRUNC, &fdo, NULL, 0) == CELL_FS_SUCCEEDED)
			{
				char blk[1024]; u64 nr = 0, nw = 0;
				while((cellFsRead(fdi, blk, sizeof(blk), &nr) == CELL_FS_SUCCEEDED) && nr)
					cellFsWrite(fdo, blk, nr, &nw);
				cellFsClose(fdo);
			}
			cellFsClose(fdi);
		}
	}
}

static int afl_clk_busca(const char *key, int *r, int *v)
{
	afl_clk_inicializa();
	int fd; if(cellFsOpen(AFL_CLOCKS, CELL_FS_O_RDONLY, &fd, NULL, 0) != CELL_FS_SUCCEEDED) return 0;
	char blk[1024], ln[200]; int lp = 0, skip = 0, res = 0; u64 nr = 0; char want[20];
	snprintf(want, sizeof(want), "c.%s=", key); const int wl = strlen(want);
	while(!res && (cellFsRead(fd, blk, sizeof(blk), &nr) == CELL_FS_SUCCEEDED) && nr)
	{
		for(u64 i = 0; (i <= nr) && !res; i++)
		{
			const char c = (i < nr) ? blk[i] : 0;
			if(i == nr) break;
			if(c == '\n' || c == '\r')
			{
				ln[lp] = 0;
				if(!skip && lp >= wl && !strncasecmp(ln, want, wl))
				{
					const char *p = ln + wl; double a, b;
					if(afl_num(&p, &a) && (*p == ';') && (p++, afl_num(&p, &b)) && afl_clk_ok((int)a, (int)b)) { *r = (int)a; *v = (int)b; res = 1; }
					else res = -1;
				}
				lp = 0; skip = 0;
			}
			else if(lp < (int)sizeof(ln) - 1) ln[lp++] = c; else skip = 1;
		}
	}
	if(!res && lp && !skip && lp >= wl)
	{
		ln[lp] = 0;
		if(!strncasecmp(ln, want, wl)) { const char *p = ln + wl; double a, b;
			if(afl_num(&p, &a) && (*p == ';') && (p++, afl_num(&p, &b)) && afl_clk_ok((int)a, (int)b)) { *r = (int)a; *v = (int)b; res = 1; } else res = -1; }
	}
	cellFsClose(fd);
	return res;
}

static int afl_clk_grava(const char *key, int r, int v, const char *nome)
{
	char ln[160], nm[64]; afl_limpa(nm, sizeof(nm), nome);
	if(!file_exists(AFL_CLOCKS)) { if(save_file(AFL_CLOCKS, AFL_CLK_HDR, SAVE_ALL) != CELL_FS_SUCCEEDED) return 0; }
	else
	{
		const u64 sz = file_size(AFL_CLOCKS); char c = '\n';
		if(sz > 0 && read_file(AFL_CLOCKS, &c, 1, (s32)(sz - 1)) == 1 && c != '\n') afl_arq_append(AFL_CLOCKS, "\r\n", 0);
	}
	snprintf(ln, sizeof(ln), "c.%s=%i;%i;%s\r\n", key, r, v, nm);
	return afl_arq_append(AFL_CLOCKS, ln, 0);
}

static void afl_clk_aplica(int r, int v)
{
	set_rsxclocks((u8)(r / 50), (u8)(v / 25));
	pergame_overclocking = true;
}

static void afl_clk_cena(const char *key, const char *nome, u8 gpu2_do_webman)
{
	int r = 0, v = 0; char ev[200];
	strcopy(afl_clk_key, key);
	const int b = afl_clk_busca(key, &r, &v);
	if(b > 0)
	{
		afl_clk_aplica(r, v);
		snprintf(ev, sizeof(ev), "CLOCK POR JOGO: %s | rsx %i vram %i MHz (linha do AUTOFAN_CLOCKS.txt)", key, r, v); afl_ev(ev);
		return;
	}
	if(gpu2_do_webman) set_rsxclocks(webman_config->gpu2_core, webman_config->gpu2_vram);
	if(b < 0) { snprintf(ev, sizeof(ev), "CLOCK POR JOGO: %s | linha fora do formato/faixa no AUTOFAN_CLOCKS.txt - ignorada (fica o do webMAN)", key); afl_ev(ev); return; }
	r = get_rsxclock(GPU_CORE_CLOCK); v = get_rsxclock(GPU_VRAM_CLOCK);
	if(!afl_clk_ok(r, v)) { snprintf(ev, sizeof(ev), "CLOCK POR JOGO: %s | clock do console ilegivel (%i/%i) - nada gravado", key, r, v); afl_ev(ev); return; }
	const int ok = afl_clk_grava(key, r, v, nome);
	snprintf(ev, sizeof(ev), "CLOCK POR JOGO: %s registrado | rsx %i vram %i MHz (clock em uso)%s", key, r, v, ok ? "" : " | FALHA ao gravar"); afl_ev(ev);
}

static u8 afl_psx_disc(void)
{
	#ifdef COBRA_ONLY
	unsigned int rd = 0, ed = 0, idt = 0;
	cobra_get_disc_type(&rd, &ed, &idt);
	return ((ed == DISC_TYPE_PSX_CD) || (idt == DISC_TYPE_PSX_CD)) ? 1 : 0;
	#else
	return 0;
	#endif
}

static u8 afl_id_ps3(const char *id)
{
	if(strlen(id) != 9) return 0;
	for(int i = 0; i < 4; i++) if(id[i] < 'A' || id[i] > 'Z') return 0;
	for(int i = 4; i < 9; i++) if(id[i] < '0' || id[i] > '9') return 0;
	return 1;
}

static void afl_clk_jogo(void)
{
	#ifdef WM_REQUEST
	wait_for_title_id();
	#else
	for(u8 k = 0; (k < 10) && !*_game_TitleID; k++) { get_game_info(); if(!*_game_TitleID) sys_ppu_thread_sleep(1); }
	#endif
	char id[12]; int j = 0;
	for(int i = 0; _game_TitleID[i] && j < 11; i++) { char c = _game_TitleID[i]; if(c >= 'a' && c <= 'z') c -= 32; if((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') id[j++] = c; }
	id[j] = 0;
	if(!strcmp(id, "RELOADXMB")) { set_rsxclocks(webman_config->gpu2_core, webman_config->gpu2_vram); return; }
	if(afl_psx_disc() && !afl_id_ps3(id)) { afl_clk_cena("PS1", "modo PS1", 1); return; }
	if(j >= 3) { char nm[64]; afl_limpa(nm, sizeof(nm), _game_Title); afl_clk_cena(id, nm, 1); return; }
	set_rsxclocks(webman_config->gpu2_core, webman_config->gpu2_vram);
	afl_ev("CLOCK POR JOGO: o codigo do jogo nao apareceu - fica o clock do webMAN (nada gravado)");
}

static void afl_sel_clock(char *buffer, const char *rotulo, const char *nome, int atual, int passo, int base)
{
	char op[128];
	snprintf(op, sizeof(op), "%s <select name=\"%s\" autocomplete=\"off\"><option value=\"0000\">Default</option>", rotulo, nome); concat(buffer, op);
	for(int m = base; m <= 1200; m += passo) { snprintf(op, sizeof(op), "<option value=\"%04i\"%s>%i Mhz</option>", m, (m == atual) ? ITEM_SELECTED : "", m); concat(buffer, op); }
	for(int m = base - passo; m >= 300; m -= passo) { snprintf(op, sizeof(op), "<option value=\"%04i\"%s>%i Mhz</option>", m, (m == atual) ? ITEM_SELECTED : "", m); concat(buffer, op); }
	concat(buffer, "</select>");
}

static void afl_clk_wd_zera(void)
{
	afl_clk_manual_cena = 0;
	afl_clk_wd_tent     = 0;
	afl_clk_wd_cd       = 0;
	afl_clk_wd_av       = 0;
}

static int afl_clk_pagina_salva(void)
{
	afl_cfg_mudou = 1;
	afl_clk_wd_zera();
	if(!webman_config->fa2_clkj || !*afl_clk_key) return 0;
	int r = 0, v = 0; char ev[160];
	if(afl_clk_busca(afl_clk_key, &r, &v) <= 0) return 0;
	if((get_rsxclock(GPU_CORE_CLOCK) != r) || (get_rsxclock(GPU_VRAM_CLOCK) != v)) afl_clk_aplica(r, v);
	snprintf(ev, sizeof(ev), "CLOCK POR JOGO: pagina salva - %s fica em rsx %i vram %i MHz (relido)", afl_clk_key, r, v); afl_ev(ev);
	return 1;
}

/* V14 R7-v10 UI4c: Watchdog de clock RSX/VRAM (XMB e in-game).
   Garante que o clock salvo (ou a linha de AUTOFAN_CLOCKS.txt quando Clock por jogo=1) permaneca ativo,
   mesmo se o webMAN/jogo tentar devolver para Default. Pausa em PS2 e apos combo manual SELECT+L2+setas. */
static void afl_clk_watchdog(u8 ig, u8 p2)
{
	if(afl_clk_wd_cd > 0) afl_clk_wd_cd--;
	if(p2 || afl_clk_manual_cena) return;

	const u16 t_ini = ig ? (u16)AFL_P(20) : (u16)AFL_P(10);
	const u16 t_per = (u16)AFL_P(30);
	if(afl_cena_n < t_ini) return;
	if(afl_cena_n != t_ini && ((afl_cena_n - t_ini) % t_per) != 0) return;

	int exp_r = 0, exp_v = 0;
	const char *orig = ig ? "JOGO" : "XMB";
	u8 de_arq = 0;

	if(!ig)
	{
		exp_r = 50 * (int)(webman_config->gpu_core);
		exp_v = 25 * (int)(webman_config->gpu_vram);
	}
	else
	{
		exp_r = 50 * (int)(webman_config->gpu2_core);
		exp_v = 25 * (int)(webman_config->gpu2_vram);
		if(webman_config->fa2_clkj)
		{
			/* Se afl_clk_key ainda nao foi preenchido no arranque do jogo, tenta identificar sem bloquear */
			if(!*afl_clk_key)
			{
				if(!*_game_TitleID) get_game_info();
				char id[12]; int j = 0;
				for(int i = 0; _game_TitleID[i] && j < 11; i++)
				{
					char c = _game_TitleID[i];
					if(c >= 'a' && c <= 'z') c -= 32;
					if((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') id[j++] = c;
				}
				id[j] = 0;
				if(afl_psx_disc() && !afl_id_ps3(id)) strcopy(afl_clk_key, "PS1");
				else if(j >= 3 && strcmp(id, "RELOADXMB")) strcopy(afl_clk_key, id);
			}
			if(*afl_clk_key)
			{
				int rj = 0, vj = 0;
				const int b = afl_clk_busca(afl_clk_key, &rj, &vj);
				if(b > 0)
				{
					exp_r = rj; exp_v = vj; de_arq = 1; orig = afl_clk_key;
				}
				else if(b == 0 && afl_cena_n == t_ini && exp_r > 0 && exp_v > 0)
				{
					/* Jogo novo ainda nao gravado por afl_clk_jogo(): aplica global e registra em AUTOFAN_CLOCKS.txt */
					char nm[64]; afl_limpa(nm, sizeof(nm), _game_Title);
					set_rsxclocks((u8)(exp_r / 50), (u8)(exp_v / 25));
					int rr = get_rsxclock(GPU_CORE_CLOCK), vv = get_rsxclock(GPU_VRAM_CLOCK);
					if(afl_clk_ok(rr, vv)) afl_clk_grava(afl_clk_key, rr, vv, nm);
				}
			}
		}
	}

	if(exp_r <= 0 && exp_v <= 0) return; /* Default/Default escolhido pelo usuario */

	const int cur_r = get_rsxclock(GPU_CORE_CLOCK);
	const int cur_v = get_rsxclock(GPU_VRAM_CLOCK);
	if(cur_r <= 0 && cur_v <= 0) return; /* CFW sem suporte a leitura de clock RSX */

	const u8 bad_r = (exp_r > 0 && cur_r != exp_r) ? 1 : 0;
	const u8 bad_v = (exp_v > 0 && cur_v != exp_v) ? 1 : 0;
	if(!bad_r && !bad_v)
	{
		afl_clk_wd_tent = 0;
		afl_clk_wd_av   = 0;
		return;
	}

	if(afl_clk_wd_tent >= 3)
	{
		if(!afl_clk_wd_av && afl_log_ativo())
		{
			char ev[160];
			snprintf(ev, sizeof(ev), "CLOCK WATCHDOG: limite de 3 tentativas atingido em %s (mantendo %i/%i MHz)", orig, cur_r, cur_v);
			afl_ev(ev);
		}
		afl_clk_wd_av = 1;
		return;
	}
	if(afl_clk_wd_cd > 0) return;

	const u8 tc = (u8)((exp_r > 0) ? (exp_r / 50) : 0);
	const u8 tv = (u8)((exp_v > 0) ? (exp_v / 25) : 0);
	set_rsxclocks(tc, tv);
	if(de_arq) pergame_overclocking = true;
	afl_clk_wd_tent++;
	afl_clk_wd_cd = (u16)AFL_P(15);

	if(afl_log_ativo())
	{
		char ev[180];
		snprintf(ev, sizeof(ev), "CLOCK CORRIGIDO (watchdog): lido %i/%i -> reaplicado %i/%i MHz (%s%s) [t%u/3]",
			cur_r, cur_v, exp_r, exp_v, de_arq ? "AUTOFAN_CLOCKS " : "", orig, (unsigned)afl_clk_wd_tent);
		afl_ev(ev);
	}
}
#else
static void afl_clk_wd_zera(void) { afl_clk_manual_cena = 0; }
static void afl_clk_watchdog(u8 ig, u8 p2) { (void)ig; (void)p2; }
static int afl_clk_pagina_salva(void) { afl_cfg_mudou = 1; return 0; }
#endif // OVERCLOCKING

// ---------------------------------------------------------------------------- funcao EMERGENCIA Universal (V11)
static void afl_engine_info(int *fmin_o, int *fmax_o, int *xmb_eq_o, double *axmb_o,
                           int *dut_anc_o, int *dut_nxt_o,
                           double *r60c_o, double *r60r_o, double *vc_o, double *vr_o)
{
	const int usa_gd = dfan_engine_usa_gd_trend((int)afl_engine_idx);
	if(fmin_o)    *fmin_o    = afl_kiss.fanmin;
	if(fmax_o)    *fmax_o    = afl_kiss.fanmax;
	if(xmb_eq_o)  *xmb_eq_o  = afl_kiss.xmb_eq_pwm;
	if(axmb_o)    *axmb_o    = afl_kiss.xmb_eq_alvo;
	if(dut_anc_o) *dut_anc_o = afl_dut_anc_pwm();
	if(dut_nxt_o) *dut_nxt_o = afl_dut_next_pwm();
	if(r60c_o)    *r60c_o    = usa_gd ? afl_gd_vc : afl_kiss.tel_vc_cpm;
	if(r60r_o)    *r60r_o    = usa_gd ? afl_gd_vr : afl_kiss.tel_vr_cpm;
	if(vc_o)      *vc_o      = usa_gd ? afl_gd_vc : afl_kiss.tel_vc_cpm;
	if(vr_o)      *vr_o      = usa_gd ? afl_gd_vr : afl_kiss.tel_vr_cpm;
}

static void afl_emg_liga_caixa_preta(const char *motivo, double t1, double t2, int pwm)
{
	const u8 ja_gravava = afl_log_ativo();
	afl_emerg_log = 1;
	if(!ja_gravava)
	{
		cellFsMkdir("/dev_hdd0/plugins", DMODE); cellFsMkdir(AFL_DIR, DMODE);
		afl_log_zera_ram();
		afl_log_arquiva();
		afl_log_cabecalho("EMERGENCIA (log ativado automatico)");
		afl_tb_prev = afl_tb_now();
		afl_log_ativo_ant = 1;
	}
	char ev[240], c1[12], c2[12], fs[12], r1[12], r2[12];
	afl_dec(c1, t1, 2); afl_dec(c2, t2, 2);
	afl_dec(fs, afl_emg_fator, 2);
	double r60c_e = 0.0, r60r_e = 0.0;
	afl_engine_info(NULL, NULL, NULL, NULL, NULL, NULL, &r60c_e, &r60r_e, NULL, NULL);
	afl_dec(r1, r60c_e, 2); afl_dec(r2, r60r_e, 2);
	snprintf(ev, sizeof(ev), "EMERGENCIA [%s]: flags=0x%02X | CPU %s RSX %s C | PWM %i | fator %s | r60 %s/%s C/min",
		motivo, (unsigned)afl_emg_flags, c1, c2, pwm, fs, r1, r2);
	afl_ev(ev);
}

static void afl_desliga_executa(double tmax, double t_dsl)
{
	if(fan_ps2_mode || ps2_classic_mounted || afl_sem >= 2) return;
	sys_timer_usleep(500000);
	double a, b; u32 ra, rb;
	const int ok = afl_le(0, &a, &ra) && afl_le(1, &b, &rb);
	const double t2x = ok ? ((a > b) ? a : b) : 0.0, dif = (t2x > tmax) ? (t2x - tmax) : (tmax - t2x);
	char ev[240], ca[16], cb[16], ds[12];
	afl_dec(ds, t_dsl, 2);
	if(!ok || (t2x < t_dsl) || (dif > 1.0))
	{
		if(afl_log_ativo())
		{
			snprintf(ev, sizeof(ev), "DESLIGAMENTO CANCELADO: 2a leitura %s (passada %i C / lim %s C)", ok ? "nao confirmou" : "sem os dois sensores", (int)tmax, ds);
			afl_ev(ev);
		}
		return;
	}
	const int real_80  = (t2x >= 80.0) ? 1 : 0;
	const int eff_desl = (afl_emerg_desl_en || !afl_emerg_teste || real_80) ? 1 : 0;
	afl_emerg_log = 1;
	afl_dec(ca, a, 2); afl_dec(cb, b, 2);
	char data[12], hora[10]; afl_agora(data, hora);
	const char *enm = dfan_emerg_nome((int)afl_emerg_idx);
	if(!eff_desl)
	{
		snprintf(ev, sizeof(ev), "# %s %s DESLIGAMENTO SIMULADO (%s): CELL %s RSX %s C >= %s C (2a leitura OK, alivio fan ativado) | fan %i%% (PWM %i)\r\n",
				 data, hora, enm, ca, cb, ds, afl_pct(old_fan), old_fan);
		afl_log_append(ev, 1);
		afl_diag_ev('M', enm, "SHUTDOWN_SIM", "corte simulado confirmado -> alivio automatico", 2);
		afl_diag_salva(1);
		afl_emg_st.sim_alivio_ativo = 1;
		show_msg("TESTE: OVERHEAT SHUTDOWN\n(SIMULADO - alivio fan ativo)");
		return;
	}
	snprintf(ev, sizeof(ev), "# %s %s DESLIGAMENTO TERMICO (%s): CELL %s RSX %s C >= %s C sem controle + 2a leitura | fan %i%% (PWM %i)\r\n",
			 data, hora, enm, ca, cb, ds, afl_pct(old_fan), old_fan);
	afl_log_append(ev, 1);
	afl_diag_inc_now(dfan_engine_count() > 0 ? dfan_engine_nome((int)afl_engine_idx) : "BASE", AFL_DM_CORTE_83);
	afl_diag_ev('A', enm, "SHUTDOWN_83", "corte limpo confirmado", 2);
	afl_diag_salva(1);
	show_msg("OVERHEAT: SHUTDOWN"); sys_ppu_thread_sleep(2);
	del_turnoff(1);
	vsh_shutdown();
}

static int afl_pwm_retorno_imediato(double t1, double t2, double sb_d, double a_xmb,
                                    double a1, double a2, int ig, int fanmin, int fanmax);

/* Despachante unificado da emergencia termica (E10 / E00 / fallback base):
 * funciona em AutoFan, Manual, SYSCON e build 0-engines com os 6 parametros de AUTOFAN_PRESETS.txt. */
static int afl_emerg_passo(double t1, double t2, double a1_eff, double a2_eff, double tol,
                           int pwm_req, int pwm_cur, u8 ig, u8 p2, char modo_c, u32 dt_ms,
                           int *glitch_rej_o, double *v_obs_o, int *pwm_des_o)
{
	if(glitch_rej_o) *glitch_rej_o = 0;
	if(v_obs_o)      *v_obs_o      = 0.0;
	if(pwm_des_o)    *pwm_des_o    = -1;
	if(p2) { afl_emerg_fan100 = 0; afl_base_emg_ativo = 0; return -1; }

	if(!afl_emg_st_ini) { dfan_emg_init(&afl_emg_st); afl_emg_st_ini = 1; }
	afl_emerg_sanitiza_cfg();

	dfan_emg_cfg_t ecfg;
	dfan_emg_in_t  ein;
	dfan_emg_out_t eout;
	int fmin_p = MIN_FANSPEED_8BIT, fmax_p = 255, xmb_eq = 0, p_anc = 72, p_dut_j = 77;
	double axmb_m = 0.0, r60c_e = 0.0, r60r_e = 0.0, vc_e = 0.0, vr_e = 0.0;
	afl_engine_info(&fmin_p, &fmax_p, &xmb_eq, &axmb_m, &p_anc, &p_dut_j, &r60c_e, &r60r_e, &vc_e, &vr_e);

	ecfg.t_aviso    = (double)afl_emerg_temp_c100 / 100.0;
	ecfg.t_desl     = (double)afl_emerg_desl_c100 / 100.0;
	ecfg.t_precorte = (ecfg.t_aviso + ecfg.t_desl) * 0.5;
	ecfg.teste_en   = afl_emerg_teste ? 1 : 0;
	ecfg.atuar_en   = afl_emerg_atuar ? 1 : 0;
	ecfg.desl_en    = afl_emerg_desl_en ? 1 : 0;

	if(afl_emg_alv_car > 0)
	{
		double e_now = afl_max_d(t1 - a1_eff, t2 - a2_eff);
		if(e_now <= tol) afl_emg_alv_car = 0;
		else afl_emg_alv_car--;
	}

	ein.t1          = t1;
	ein.t2          = t2;
	ein.a1_eff      = a1_eff;
	ein.a2_eff      = a2_eff;
	ein.tol         = tol;
	ein.pwm_req     = pwm_req;
	ein.pwm_cur     = (pwm_cur >= (int)MIN_FANSPEED_8BIT) ? pwm_cur : pwm_req;
	ein.fmin_p      = fmin_p;
	ein.fmax_p      = fmax_p;
	ein.teto_pwm    = AFL_EMG_TETO_PWM;
	ein.xmb_eq      = xmb_eq;
	ein.axmb_m      = axmb_m;
	ein.p_anc       = p_anc;
	ein.p_dut_j     = p_dut_j;
	ein.r60_c       = r60c_e;
	ein.r60_r       = r60r_e;
	ein.vc_ext      = (modo_c == 'A') ? vc_e : afl_gd_vc;
	ein.vr_ext      = (modo_c == 'A') ? vr_e : afl_gd_vr;
	ein.em_jogo     = ig ? 1 : 0;
	ein.modo_c      = (int)modo_c;
	ein.sem_sens    = (int)afl_sem;
	ein.por_boost   = (modo_c == 'A' && (afl_kiss.tel_flags & DKISS_TF_BOOST) &&
	                   afl_max_d(t1 - a1_eff, t2 - a2_eff) <= 0.0 &&
	                   afl_max_d(t1, t2) < ecfg.t_aviso - 5.0 && afl_sem == 0) ? 1 : 0;
	ein.alv_car_s   = (int)afl_emg_alv_car;
	ein.has_engines = (dfan_engine_count() > 0) ? 1 : 0;
	ein.dt_ms       = (unsigned int)dt_ms;

	const u8 est_ant   = afl_emg_estagio;
	const u8 flags_ant = afl_emg_flags;
	dfan_emerg_exec((int)afl_emerg_idx, &afl_emg_st, &ecfg, &ein, &eout);

	afl_emg_estagio  = (u8)eout.estagio;
	afl_emg_flags    = (u8)eout.flags;
	afl_emg_fator    = eout.fator;
	afl_emerg_fan100 = eout.precorte ? 1 : 0;

	if(glitch_rej_o) *glitch_rej_o = eout.glitch_rej;
	if(v_obs_o)      *v_obs_o      = eout.v_obs;
	if(pwm_des_o)    *pwm_des_o    = eout.pwm_desejado;

	const char *enm = dfan_emerg_nome((int)afl_emerg_idx);
	const char *d_eng = (modo_c == 'A' && dfan_engine_count() > 0) ? dfan_engine_nome((int)afl_engine_idx) : "BASE";

	if(eout.glitch_rej)
	{
		afl_diag_ev(modo_c, enm, "GLITCH_REJ", "salto >10 C/s rejeitado (1 tick)", 1);
		return eout.pwm_out;
	}

	if((eout.flags & DFAN_EMGF_SENSOR) && !(flags_ant & DFAN_EMGF_SENSOR))
	{
		afl_diag_inc_now("BASE", AFL_DM_FALHA_SENS);
		afl_diag_ev(modo_c, enm, "SENS_FAIL", (afl_sem >= 2) ? "falha 2 sensores" : "falha 1 sensor", 2);
	}

	if(eout.liga_caixa)
	{
		afl_emg_liga_caixa_preta(eout.motivo ? eout.motivo : "EMERGENCIA", t1, t2, (eout.pwm_desejado >= 0) ? eout.pwm_desejado : pwm_cur);
	}

	if(est_ant == 0 && eout.estagio >= 1)
	{
		if(afl_ui_cena.guarda_alertas < 65000U) afl_ui_cena.guarda_alertas++;
		afl_diag_inc_now(d_eng, AFL_DM_ALERTA_E1);
		afl_diag_ev(modo_c, enm, "EMG_E1", eout.motivo ? eout.motivo : "caixa-preta acionada", 1);
	}

	if(est_ant < 2 && eout.estagio >= 2)
	{
		if(afl_ui_cena.guarda_emerg < 65000U) afl_ui_cena.guarda_emerg++;
		afl_diag_inc_now(d_eng, AFL_DM_EMERG_E2);
		afl_diag_ev(modo_c, enm, "EMG_E2", eout.motivo ? eout.motivo : "alerta termico validado", 2);
	}

	if(eout.force_auto && dfan_engine_count() > 0)
	{
		const int pid_idx = dfan_engine_find_by_name("PID");
		const int precisa_trocar = (modo_c != 'A' || (pid_idx >= 0 && (int)afl_engine_idx != pid_idx)) ? 1 : 0;
		if(precisa_trocar)
		{
			int hw_p = (int)old_fan;
			if(modo_c == 'S' && get_fan_policy_offset && !is_ingame_first_15_seconds())
			{
				u8 st_e = 0, md_e = 0, sp_e = 0, un_e = 0;
				sys_sm_get_fan_policy(0, &st_e, &md_e, &sp_e, &un_e);
				if(sp_e >= MIN_FANSPEED_8BIT) { old_fan = sp_e; hw_p = (int)sp_e; }
			}
			const double sb_e = (afl_sb_ok > 0 && afl_sb_c100 > 0) ? ((double)afl_sb_c100 / 100.0) : 0.0;
			const double ax_e = (double)afl_xmb_c100 / 100.0;
			const double a1_e = ig ? ((double)afl_cell_c100 / 100.0) : ax_e;
			const double a2_e = ig ? ((double)afl_rsx_c100  / 100.0) : ax_e;
			webman_config->fanc      = ENABLED;
			webman_config->man_speed = FAN_AUTO;
			max_temp                 = webman_config->dyn_temp;
			afl_af_modo              = 3U;
			afl_base_emg_ativo       = 0;
			if(pid_idx >= 0)
			{
				afl_engine_idx = (u8)pid_idx;
				afl_engine_ant = (u8)pid_idx;
				afl_engine_sync_flags();
			}
			dfan_kiss_limites(&afl_kiss, webman_config->minfan, webman_config->maxfan);
			{
				int p_ini = afl_pwm_retorno_imediato(t1, t2, sb_e, ax_e, a1_e, a2_e, (int)ig, afl_kiss.fanmin, AFL_EMG_TETO_PWM);
				if(hw_p > p_ini && hw_p <= AFL_EMG_TETO_PWM) p_ini = hw_p;
				if(p_ini < (int)MIN_FANSPEED_8BIT) p_ini = (int)MIN_FANSPEED_8BIT;
				if(p_ini > AFL_EMG_TETO_PWM) p_ini = AFL_EMG_TETO_PWM;
				if(p_ini != (int)old_fan || !old_fan) { set_fan_speed((u8)p_ini); old_fan = (u8)p_ini; }
				dfan_purge_cancela(&afl_pg);
				dfan_purge_sync_cena(&afl_pg, (int)ig);
				dfan_kiss_reset_fresco(&afl_kiss, p_ini);
				afl_pat_gd.autoriza_ticks = 4;
			}
			afl_diag_ev(modo_c, enm, "EMG_TO_PID", "resgate termico -> PID (preset corrente mantido)", 2);
			if(afl_log_ativo()) afl_ev("EMERGENCIA RESGATE: entrega direta ao PID (preset corrente mantido)");
		}
	}

	if(eout.show_popup)
	{
		char msg[160], c1[12], c2[12], fs[12], pf[12];
		if((eout.flags & DFAN_EMGF_SENSOR) && afl_sem >= 2)
		{
			int p_sh = (eout.pwm_out >= 0) ? eout.pwm_out : pwm_cur;
			afl_fmt_pct10(pf, (u8)p_sh);
			snprintf(msg, sizeof(msg), "FALHA NOS SENSORES (%s)!\nVolte para a XMB\nFAN segura: %s%% (0x%02X)", enm, pf, (unsigned)p_sh);
		}
		else if(eout.flags & DFAN_EMGF_SENSOR)
		{
			snprintf(msg, sizeof(msg), "FALHA NO SENSOR (%s)!\nControle ativo pelo outro sensor", (afl_f1 > AFL_CARENCIA) ? "CELL" : "RSX");
		}
		else
		{
			int p_sh = (eout.pwm_out >= 0) ? eout.pwm_out : ((eout.pwm_desejado >= 0) ? eout.pwm_desejado : pwm_cur);
			afl_dec(c1, t1, 2); afl_dec(c2, t2, 2);
			afl_dec(fs, eout.fator, 2);
			afl_fmt_pct10(pf, (u8)p_sh);
			snprintf(msg, sizeof(msg), "ALERTA TERMICO (%s | f %s)\nCPU: %s°C  RSX: %s°C\nFAN: %s%% - %s",
				enm, fs, c1, c2, pf, eout.motivo ? eout.motivo : "Verifique refrigeracao");
		}
		show_msg(msg);
	}

	if(eout.encerrou)
	{
		if(afl_log_ativo()) { afl_ev("EMERGENCIA ENCERRADA: temperaturas estaveis na faixa segura"); afl_log_flush(0); }
		afl_emerg_log = 0;
		if(afl_base_emg_ativo)
		{
			afl_base_emg_ativo = 0;
			if(modo_c == 'M' && webman_config->fanc && !max_temp)
				set_fan_speed(webman_config->man_speed);
			else if(modo_c == 'S' && !webman_config->fanc)
				restore_fan(SYSCON_MODE);
		}
		if(!afl_gravar_logs) { afl_log_zera_ram(); afl_log_ativo_ant = 0; }
	}

	if(eout.req_desl)
	{
		const double tmax = (t1 >= t2) ? t1 : t2;
		afl_desliga_executa(tmax, ecfg.t_desl);
	}

	return eout.pwm_out;
}

// ---------------------------------------------------------------------------- linha do LOG_TEMP (esquema v2, 44 colunas)
static void afl_linha(double t1, double t2, double a1, double a2, char modo, u32 dt_ms)
{
	if(!afl_log_ativo()) return;
	static char ln[640];
	char data[12], hora[10], c1[24], c2[24], lido[8] = "-", p4[24], m4[6], pd[16] = "-", pe[16] = "-", cl[2] = "-", app[16], gl[8];
	char a1_s[12], a2_s[12], tl_s[12], ae1_s[12], ae2_s[12];
	char rc_hex[12] = "-", rr_hex[12] = "-", freg[16] = "-", preq[16] = "-", ppct[12], sb_s[24] = "-", fdel_s[12] = "-", soak_s[8] = "-";
	char alv_eff[24] = "-", err_s[16] = "-", r60c_s[16] = "-", r60r_s[16] = "-", vsc_s[16] = "-", vsr_s[16] = "-";
	char emac_s[16] = "-", emar_s[16] = "-", mest[16] = "-", mdir[8] = "-", mconf[32] = "-", mpis[24] = "-", mcnt[20] = "-", mflg[24] = "-";
	afl_agora(data, hora);
	const u32 up = afl_up_s();

	/* Leitura direta do registrador de fan (syscall 409: status, mode, speed, unknown) */
	u8 pwm_log = old_fan;
	if(get_fan_policy_offset && !is_ingame_first_15_seconds())
	{
		u8 st = 0, md = 0, sp = 0, un = 0;
		sys_sm_get_fan_policy(0, &st, &md, &sp, &un);
		if(sp >= MIN_FANSPEED_8BIT && (!old_fan || !webman_config->fanc))
			pwm_log = sp;
		snprintf(lido, sizeof(lido), "%i", sp);
		snprintf(freg, sizeof(freg), "%02X:%02X:%02X:%02X", (unsigned)st, (unsigned)md, (unsigned)sp, (unsigned)un);
	}

	/* Temperaturas exatas (8 casas) e registradores brutos 32 bits (syscall 383) */
	if(afl_raw1) { afl_raw_txt(c1, afl_raw1); snprintf(rc_hex, sizeof(rc_hex), "%08X", (unsigned)afl_raw1); } else strcopy(c1, "-");
	if(afl_raw2) { afl_raw_txt(c2, afl_raw2); snprintf(rr_hex, sizeof(rr_hex), "%08X", (unsigned)afl_raw2); } else strcopy(c2, "-");

	/* PWM de alta precisao */
	if(afl_pwm_req >= 0) snprintf(preq, sizeof(preq), "%i", afl_pwm_req);
	afl_dec(ppct, (double)pwm_log * 100.0 / 255.0, 2);

	/* Colunas compativeis v1 */
	snprintf(p4, sizeof(p4), "%i,%i,%i,%i", afl_pwm4[0], afl_pwm4[1], afl_pwm4[2], afl_pwm4[3]);
	memcpy(m4, afl_mot4, 4); m4[4] = 0;
	if(afl_pdin >= 0) { snprintf(pd, sizeof(pd), "%i", (int)(afl_pdin * 10.0 + 0.5)); cl[0] = (afl_pdin < 35.7) ? 'L' : (afl_pdin > 38.1) ? 'P' : 'M'; }
	if(afl_peq >= 0) snprintf(pe, sizeof(pe), "%i", (int)(afl_peq * 10.0 + 0.5));
	if(fan_ps2_mode || ps2_classic_mounted) strcopy(app, "PS2");
	else if(!IS_INGAME) strcopy(app, "XMB");
	else if(*afl_clk_key) strcopy(app, afl_clk_key);
	else if(*_game_TitleID) afl_limpa(app, sizeof(app), _game_TitleID);
	else strcopy(app, "JOGO");
	strcopy(gl, "0");

	/* Variaveis internas em tempo real (45 colunas 100% compativeis entre AutoFan V5.1.5 e AutoFan Kiss 1.0) */
	if(modo == 'A' && afl_kiss_ativo())
	{
		char cd_s[10], cu_s[10];
		const int fl = afl_kiss.tel_flags;
		afl_dec(ae1_s, afl_kiss.tel_a1_eff, 2); afl_dec(ae2_s, afl_kiss.tel_a2_eff, 2);
		snprintf(alv_eff, sizeof(alv_eff), "%s/%s", ae1_s, ae2_s);
		afl_dec(err_s,  afl_kiss.tel_e, 3);
		afl_dec(r60c_s, afl_kiss.tel_vc_cpm, 3);
		afl_dec(r60r_s, afl_kiss.tel_vr_cpm, 3);
		afl_dec(vsc_s,  afl_kiss.tc_f, 2);
		afl_dec(vsr_s,  afl_kiss.tr_f, 2);
		afl_dec(emac_s, afl_kiss.tel_vc_cpm, 2);
		afl_dec(emar_s, afl_kiss.tel_vr_cpm, 2);
		snprintf(mest, sizeof(mest), "k%is%i", afl_kiss.idx_cur, afl_kiss.sb_boot_ok);
		snprintf(mdir, sizeof(mdir), "%i", afl_kiss.dir);
		afl_dec(cd_s, afl_kiss.tel_c_dn, 2); afl_dec(cu_s, afl_kiss.tel_c_up, 2);
		snprintf(mconf, sizeof(mconf), "%s/%s/%i", cd_s, cu_s, afl_kiss.n_steps);
		snprintf(mpis, sizeof(mpis), "%i/%i/%i", afl_kiss.fanmin, afl_kiss.xmb_eq_pwm, afl_kiss.idx_cur);
		snprintf(mcnt, sizeof(mcnt), "0/%i/%i", afl_kiss.cnt_up, afl_kiss.cnt_dn);
		snprintf(mflg, sizeof(mflg), "U%iD%iV%iF%iB%iW%iP%iS%i%i",
			(fl & 1) ? 1 : 0, (fl & 2) ? 1 : 0, (fl & 4) ? 1 : 0, (fl & 8) ? 1 : 0, (fl & 16) ? 1 : 0, (fl & 32) ? 1 : 0, (fl & 64) ? 1 : 0,
			(int)afl_ok1, (int)afl_ok2);
	}
	else
	{
		snprintf(mflg, sizeof(mflg), "S%i%i", (int)afl_ok1, (int)afl_ok2);
	}

	if(afl_sb_ok > 0 && afl_sb_raw) afl_raw_txt(sb_s, afl_sb_raw);
	if(modo == 'A' && afl_fan_delta_c10 != AFL_DELTA_NA) afl_fmt_s10(fdel_s, afl_fan_delta_c10);
	if(afl_soak_pct >= 0) snprintf(soak_s, sizeof(soak_s), "%i", (int)afl_soak_pct);
	afl_dec(a1_s, a1, 2); afl_dec(a2_s, a2, 2); afl_fmt_c100(tl_s, afl_tol_c100);
	snprintf(ln, sizeof(ln),
		"%s;%s;%02i:%02i:%02i;%s;%c;%i;%i;%i;%i;%i;%s;%s;%s;%s;%s;%s;%s;%s;%c;%s;%s;%s;%s;"
		"%u;%u;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s;%s\r\n",
		data, hora, (int)(up / 3600), (int)((up / 60) % 60), (int)(up % 60), app, modo, (int)t1, (int)t2, afl_pct(pwm_log), pwm_log, (int)((afl_emerg_desl_c100 + 50U) / 100U),
		lido, c1, c2, a1_s, a2_s, tl_s, p4, m4, afl_kiss_ativo() ? 'K' : 'F', gl, pd, pe, cl,
		(unsigned)afl_n, (unsigned)dt_ms, rc_hex, rr_hex, freg, preq, ppct, alv_eff, err_s, r60c_s, r60r_s, vsc_s, vsr_s, emac_s, emar_s,
		mest, mdir, mconf, mpis, mcnt, mflg, sb_s, fdel_s, soak_s);
	afl_v3_registra(ln, dt_ms);
}


// ---------------------------------------------------------------------------- identificacao de hardware (1x no boot)
static const char *afl_idps_regiao(u8 target_id)
{
	switch(target_id)
	{
		case 0x83: return "00"; // JP
		case 0x84: return "01"; // US
		case 0x85: return "04"; // EU
		case 0x86: return "05"; // KR
		case 0x87: return "03"; // UK
		case 0x88: return "11"; // MX
		case 0x89: return "02"; // AU
		case 0x8A: return "06"; // SG
		case 0x8B: return "07"; // TW
		case 0x8C: return "08"; // RU
		case 0x8D: return "09"; // CN
		case 0x8E: return "12"; // HK
		default:   return "";   // DEX (0x82) / DECR (0x81) / desconhecido
	}
}

static void afl_idps_info(int subcode, u8 target_id, char *modelo_out, const char **cell_nm, const char **rsx_nm)
{
	const char *serie = "PS3";
	const char *reg = afl_idps_regiao(target_id);
	*cell_nm = "90nm";
	*rsx_nm  = "90nm";
	switch(subcode)
	{
		case 0x0001: serie = "CECHA";   *cell_nm = "90nm"; *rsx_nm = "90nm"; break;
		case 0x0002: serie = "CECHB";   *cell_nm = "90nm"; *rsx_nm = "90nm"; break;
		case 0x0003: serie = "CECHC";   *cell_nm = "90nm"; *rsx_nm = "90nm"; break;
		case 0x0004: serie = "CECHE";   *cell_nm = "90nm"; *rsx_nm = "90nm"; break;
		case 0x0005: serie = "CECHG";   *cell_nm = "65nm"; *rsx_nm = "90nm"; break;
		case 0x0006: serie = "CECHH";   *cell_nm = "65nm"; *rsx_nm = "90nm"; break;
		case 0x0007: serie = "CECHK";   *cell_nm = "65nm"; *rsx_nm = "65nm"; break;
		case 0x0008: serie = "CECHL";   *cell_nm = "65nm"; *rsx_nm = "65nm"; break;
		case 0x0009: serie = "CECH-20"; *cell_nm = "45nm"; *rsx_nm = "65nm"; break;
		case 0x000A: serie = "CECH-21"; *cell_nm = "45nm"; *rsx_nm = "40nm"; break;
		case 0x000B: serie = "CECH-25"; *cell_nm = "45nm"; *rsx_nm = "40nm"; break;
		case 0x000C: serie = "CECH-30"; *cell_nm = "45nm"; *rsx_nm = "40nm"; break;
		case 0x000D:
		case 0x000E:
		case 0x000F:
		case 0x0010: serie = "CECH-40"; *cell_nm = "45nm"; *rsx_nm = "40nm"; break;
		case 0x0011:
		case 0x0012: serie = "CECH-42"; *cell_nm = "45nm"; *rsx_nm = "28nm"; break;
		case 0x0013:
		case 0x0014: serie = "CECH-43"; *cell_nm = "45nm"; *rsx_nm = "28nm"; break;
		default:     serie = "";        reg = ""; break;
	}
	if(serie[0]) snprintf(modelo_out, 16, "%s%s", serie, reg); else modelo_out[0] = 0;
}

static void afl_rsx_override_arq(const char *path, char *rsx_ov, int cap)
{
	if(!path || !file_exists(path)) return;
	static char buf[1024]; _memset(buf, sizeof(buf));
	if(read_file(path, buf, sizeof(buf) - 1, 0) <= 0) return;
	const char *p = buf;
	while(*p)
	{
		while(*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++;
		if(!*p) break;
		if(*p == '#') { while(*p && *p != '\n') p++; continue; }
		if((p[0] == 'r' || p[0] == 'R') && (p[1] == 's' || p[1] == 'S') && (p[2] == 'x' || p[2] == 'X') && p[3] == '=')
		{
			const char *v = p + 4;
			int j = 0;
			while(*v == ' ' || *v == '\t') v++;
			while(*v && *v != '\r' && *v != '\n' && *v != '#' && *v != ' ' && *v != '\t' && j < cap - 1) rsx_ov[j++] = *v++;
			rsx_ov[j] = 0;
			/* Ignora rsx=AUTO / vazio */
			if(j == 0 || ((rsx_ov[0] == 'a' || rsx_ov[0] == 'A') && (rsx_ov[1] == 'u' || rsx_ov[1] == 'U'))) rsx_ov[0] = 0;
			return;
		}
		while(*p && *p != '\n') p++;
	}
}

static void afl_lit_digitos(char *dst, int cap, const char *src)
{
	int j = 0;
	while(src && *src && j < cap - 1)
	{
		if(*src >= '0' && *src <= '9') dst[j++] = *src;
		else if(j > 0) break;
		src++;
	}
	dst[j] = 0;
	if(!j) strcopy(dst, "90");
}

/* Leitura 100% somente-leitura de 64 bits em RAM LV1 via syscall 11 (inerte em PS3HEN ou sem syscalls CFW) */
static int afl_lv1_peek_raw(u64 addr, u64 *out)
{
	if(out) *out = 0ULL;
	if(payload_ps3hen) return 0;
	{
		system_call_1(SC_PEEK_LV1_COBRA, addr);
		u64 v = (u64)p1;
		if(v != 0xFFFFFFFF80010003ULL)
		{
			if(out) *out = v;
			return 1;
		}
	}
#ifndef COBRA_ONLY
	{
		u64 v = lv1_peek_cfw(addr);
		if(v != 0xFFFFFFFF80010003ULL)
		{
			if(out) *out = v;
			return 1;
		}
	}
#endif
	return 0;
}

static int afl_pref3(const char *s, const char *p)
{
	return (s[0] == p[0] && s[1] == p[1] && s[2] == p[2]) ? 1 : 0;
}

/* Cruzamento obrigatorio do plat.id (maiusculo) com o Product SubCode do IDPS */
static int afl_plat_id_bate_idps(const char *plat, int sub)
{
	if(!plat || !plat[0] || !plat[1] || !plat[2]) return 0;
	switch(sub)
	{
		case 0x0001: case 0x0002: case 0x0003: case 0x0004:
			return afl_pref3(plat, "COK");
		case 0x0005:
			return afl_pref3(plat, "SEM");
		case 0x0006: case 0x0007:
			return afl_pref3(plat, "DIA");
		case 0x0008:
			return afl_pref3(plat, "VER");
		case 0x0009:
			return afl_pref3(plat, "DYN");
		case 0x000A:
			return afl_pref3(plat, "SUR");
		case 0x000B:
			return (afl_pref3(plat, "JTP") || afl_pref3(plat, "JSD")) ? 1 : 0;
		case 0x000C:
			return afl_pref3(plat, "KTE");
		case 0x000D: case 0x000E: case 0x000F: case 0x0010:
		case 0x0011: case 0x0012: case 0x0013: case 0x0014:
			return (afl_pref3(plat, "MSX") || afl_pref3(plat, "MPX") || afl_pref3(plat, "NPX") ||
			        afl_pref3(plat, "PQX") || afl_pref3(plat, "PPX") || afl_pref3(plat, "RTX") ||
			        afl_pref3(plat, "REX")) ? 1 : 0;
		default:
			return 0;
	}
}

/* Le e valida plat.id da tabela de parametros de boot LV1 (0x2C00..0x4800, 40 B por registro) em MAIUSCULO */
static int afl_lv1_le_plat_id(int sub, char *out, int cap)
{
	if(!out || cap < 2) return 0;
	out[0] = 0;
	if(payload_ps3hen || sub <= 0) return 0;
	for(u64 a = 0x0002C00ULL; a < 0x0004800ULL; a += 8ULL)
	{
		u64 w0 = 0ULL;
		if(!afl_lv1_peek_raw(a, &w0)) return 0; /* syscalls indisponiveis: aborta imediatamente */
		if(w0 != 0x706C61742E696400ULL) continue; /* "plat.id\0" */
		u64 w1 = 1ULL, w2 = 1ULL, w3 = 1ULL, v = 0ULL;
		if(!afl_lv1_peek_raw(a +  8ULL, &w1) || w1 != 0ULL) continue;
		if(!afl_lv1_peek_raw(a + 16ULL, &w2) || w2 != 0ULL) continue;
		if(!afl_lv1_peek_raw(a + 24ULL, &w3) || w3 != 0ULL) continue;
		if(!afl_lv1_peek_raw(a + 32ULL, &v)  || v  == 0ULL) continue;
		char tmp[10];
		int n = 0, fim = 0, ok = 1;
		for(int i = 0; i < 8; i++)
		{
			char c = (char)((v >> (56 - i * 8)) & 0xFFULL);
			if(!c) { fim = 1; continue; }
			if(fim) { ok = 0; break; } /* exige terminacao NUL limpa ate o fim da palavra */
			if(c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
			if(!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z'))) { ok = 0; break; }
			tmp[n++] = c;
		}
		tmp[n] = 0;
		if(!ok || !fim || n < 3 || n > 7) continue;
		if(!afl_plat_id_bate_idps(tmp, sub)) continue;
		snprintf(out, (size_t)cap, "%s", tmp);
		return 1;
	}
	return 0;
}

static int afl_is_hex(char c)
{
	return ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) ? 1 : 0;
}

/* Valida estritamente a linha oficial do driver RSX no hvlog LV1:
   "      b03 500/650 vpe:17f shd:5f ..." | "      rsx65 a03 500/650 vpe:... shd:..."
   Exige: revisao na tabela fechada da Sony + clocks NNN/NNN (300..900) + vpe:HEX + shd:HEX */
static int afl_rsx_parse_hvlog_linha(const char *s, const char **nm_out, char *rev_out, int rev_cap)
{
	if(!s || *s != ' ') return 0;
	while(*s == ' ') s++;

	int nm_id = 90;
	const char *nm_str = "90nm";
	if(s[0] == 'r' && s[1] == 's' && s[2] == 'x')
	{
		if(s[3] == '6' && s[4] == '5' && s[5] == ' ')      { nm_id = 65; nm_str = "65nm"; s += 5; }
		else if(s[3] == '4' && s[4] == '0' && s[5] == ' ') { nm_id = 40; nm_str = "40nm"; s += 5; }
		else if(s[3] == '2' && s[4] == '8' && s[5] == ' ') { nm_id = 28; nm_str = "28nm"; s += 5; }
		else return 0;
		while(*s == ' ') s++;
	}

	/* Revisao: [A-D][0-1][0-9] seguida de espaco, conferida na tabela oficial LV1 (108 entradas) */
	char maj = s[0];
	if(maj >= 'a' && maj <= 'd') maj = (char)(maj - 'a' + 'A');
	if(!(maj >= 'A' && maj <= 'D')) return 0;
	if(!(s[1] >= '0' && s[1] <= '9' && s[2] >= '0' && s[2] <= '9' && s[3] == ' ')) return 0;
	const int rnum = (int)(s[1] - '0') * 10 + (int)(s[2] - '0');
	int rev_ok = 0;
	if(nm_id == 90)
		rev_ok = ((maj == 'A' && rnum >= 1 && rnum <= 2) ||
		          ((maj == 'B' || maj == 'C' || maj == 'D') && rnum >= 1 && rnum <= 15)) ? 1 : 0;
	else if(nm_id == 65)
		rev_ok = ((maj == 'A' || maj == 'B' || maj == 'C') && rnum >= 1 && rnum <= 15) ? 1 : 0;
	else
		rev_ok = (maj == 'A' && rnum >= 1 && rnum <= 8) ? 1 : 0;
	if(!rev_ok) return 0;

	const char d1 = s[1], d2 = s[2];
	s += 3;
	while(*s == ' ') s++;

	/* Clocks de boot NNN/NNN (300..1200 MHz, ex.: 500/650; cobre CFW OC) */
	int c1 = 0, n1 = 0;
	while(*s >= '0' && *s <= '9' && n1 < 4) { c1 = c1 * 10 + (int)(*s - '0'); s++; n1++; }
	if(n1 < 3 || c1 < 300 || c1 > 1200 || *s != '/') return 0;
	s++;
	int c2 = 0, n2 = 0;
	while(*s >= '0' && *s <= '9' && n2 < 4) { c2 = c2 * 10 + (int)(*s - '0'); s++; n2++; }
	if(n2 < 3 || c2 < 300 || c2 > 1200 || *s != ' ') return 0;
	while(*s == ' ') s++;

	/* Campos obrigatorios vpe:HEX e shd:HEX */
	if(!(s[0] == 'v' && s[1] == 'p' && s[2] == 'e' && s[3] == ':')) return 0;
	s += 4;
	int nv = 0;
	while(afl_is_hex(*s) && nv < 4) { s++; nv++; }
	if(nv < 1 || *s != ' ') return 0;
	while(*s == ' ') s++;

	if(!(s[0] == 's' && s[1] == 'h' && s[2] == 'd' && s[3] == ':')) return 0;
	s += 4;
	int ns = 0;
	while(afl_is_hex(*s) && ns < 4) { s++; ns++; }
	if(ns < 1 || (*s != ' ' && *s != '[' && *s != '\n' && *s != '\0')) return 0;

	if(nm_out) *nm_out = nm_str;
	if(rev_out && rev_cap >= 4) { rev_out[0] = maj; rev_out[1] = d1; rev_out[2] = d2; rev_out[3] = 0; }
	return 1;
}

/* Varredura somente-leitura na RAM LV1 pela linha validada "\nrsx: ... NNN/NNN vpe: shd:" */
static int afl_rsx_busca_hvlog_faixa(u64 ini, u64 fim, const char **nm_out, char *rev_out, int rev_cap)
{
	char win[17];
	int tem_prev = 0;
	u32 _pk_n = 0;
	for(u64 a = ini; a < fim; a += 8ULL)
	{
		if((++_pk_n & 511U) == 0U) { if(!working || is_mounting || refreshing_xml) return 0; sys_ppu_thread_usleep(2000); }
		u64 v = 0ULL;
		if(!afl_lv1_peek_raw(a, &v)) return 0; /* syscalls indisponiveis: aborta imediatamente */
		if(tem_prev)
		{
			for(int i = 0; i < 8; i++) win[i] = win[i + 8];
		}
		else
		{
			for(int i = 0; i < 8; i++) win[i] = 0;
		}
		for(int i = 0; i < 8; i++) win[8 + i] = (char)((v >> (56 - i * 8)) & 0xFFULL);
		win[16] = 0;
		const int k0 = tem_prev ? 0 : 8;
		tem_prev = 1;
		for(int k = k0; k <= 10; k++)
		{
			if(win[k] == '\n' && win[k + 1] == 'r' && win[k + 2] == 's' &&
			   win[k + 3] == 'x' && win[k + 4] == ':' && win[k + 5] == ' ')
			{
				char ln[64];
				int p = 0;
				for(int m = k + 5; m < 16 && p < 63; m++) ln[p++] = win[m];
				for(u64 b = a + 8ULL; b < fim && p < 56; b += 8ULL)
				{
					u64 v2 = 0ULL;
					if(!afl_lv1_peek_raw(b, &v2)) break;
					for(int i = 0; i < 8 && p < 63; i++) ln[p++] = (char)((v2 >> (56 - i * 8)) & 0xFFULL);
				}
				ln[p] = 0;
				if(afl_rsx_parse_hvlog_linha(ln, nm_out, rev_out, rev_cap)) return 1;
			}
		}
	}
	return 0;
}

static int afl_rsx_detecta_hvlog(const char **nm_out, char *rev_out, int rev_cap)
{
	if(nm_out) *nm_out = NULL;
	if(rev_out && rev_cap > 0) rev_out[0] = 0;
	if(payload_ps3hen) return 0;
	/* Janela primaria rapida (32 KB em torno de 0x656000) + faixa estendida (640 KB) */
	if(afl_rsx_busca_hvlog_faixa(0x00654000ULL, 0x0065C000ULL, nm_out, rev_out, rev_cap)) return 1;
	if(afl_rsx_busca_hvlog_faixa(0x00600000ULL, 0x006A0000ULL, nm_out, rev_out, rev_cap)) return 1;
	return 0;
}

static char afl_syscon_dbg[96] = "";

static void afl_syscon_detecta(void)
{
	afl_syscon_linha[0] = 0;
	afl_syscon_dbg[0]   = 0;

	/* Mapeamento direto via IDPS product_subcode (afl_hw_subcode) - seguro em CFW e HEN */
	switch(afl_hw_subcode)
	{
		case 0x0001: /* CECHA (COK-001) */
		case 0x0002: /* CECHB (COK-001) */
			strcopy(afl_syscon_linha, "MULLION/CXR713/SYS201/K1");
			break;
		case 0x0003: /* CECHC (COK-002) */
		case 0x0004: /* CECHE (COK-002) */
			strcopy(afl_syscon_linha, "MULLION/CXR713/SYS202/K1");
			break;
		case 0x0005: /* CECHG (SEM-001) */
			strcopy(afl_syscon_linha, "MULLION/CXR713/SYS203/K1");
			break;
		case 0x0006: /* CECHH (DIA-001) */
			strcopy(afl_syscon_linha, "MULLION/CXR714/SYS301/K1");
			break;
		case 0x0007: /* CECHJ / CECHK (DIA-002) */
			strcopy(afl_syscon_linha, "MULLION/CXR714/SYS302/K2");
			break;
		case 0x0008: /* CECHL / CECHM / CECHP / CECHQ (VER-001 - Sherwood SW-301) */
		case 0x0009: /* CECH-20xx (DYN-001) */
		case 0x000A: /* CECH-21xx (SUR-001) */
		case 0x000B: /* CECH-25xx (JTP/JSD-001) */
		case 0x000C: /* CECH-30xx (KTE-001) */
		case 0x000D: /* CECH-40xx B/C v1 (MSX/MPX) */
		case 0x000E: /* CECH-40xx A v1 (MPX-001) */
		case 0x000F: /* CECH-40xx B/C v2 */
		case 0x0010: /* CECH-40xx A v2 */
		case 0x0011: /* CECH-42xx B/C (NPX/PQX) */
		case 0x0012: /* CECH-42xx A (PPX/PQX) */
		case 0x0013: /* CECH-43xx B/C (RTX/REX) */
		case 0x0014: /* CECH-43xx A (REX-001) */
			strcopy(afl_syscon_linha, "SHERWOOD/SW-SERIES");
			break;
		default:
			if(afl_hw_subcode >= 0x0100 && afl_hw_subcode <= 0x01FF)
				strcopy(afl_syscon_linha, "MULLION/CXR713F120/DEV");
			else if(DUT_REF_TABLE.placa[0])
			{
				if(strstr(DUT_REF_TABLE.placa, "COK-001"))      strcopy(afl_syscon_linha, "MULLION/CXR713/SYS201/K1");
				else if(strstr(DUT_REF_TABLE.placa, "COK-002")) strcopy(afl_syscon_linha, "MULLION/CXR713/SYS202/K1");
				else if(strstr(DUT_REF_TABLE.placa, "SEM-001")) strcopy(afl_syscon_linha, "MULLION/CXR713/SYS203/K1");
				else if(strstr(DUT_REF_TABLE.placa, "DIA-001")) strcopy(afl_syscon_linha, "MULLION/CXR714/SYS301/K1");
				else if(strstr(DUT_REF_TABLE.placa, "DIA-002")) strcopy(afl_syscon_linha, "MULLION/CXR714/SYS302/K2");
				else if(strstr(DUT_REF_TABLE.placa, "VER-001")) strcopy(afl_syscon_linha, "SHERWOOD/SW-SERIES");
				else if(strstr(DUT_REF_TABLE.syscon, "Sherwood")) strcopy(afl_syscon_linha, "SHERWOOD/SW-SERIES");
			}
			break;
	}

	snprintf(afl_syscon_dbg, sizeof(afl_syscon_dbg), "SYSCON: idps=0x%04X | %s",
		(unsigned)afl_hw_subcode, afl_syscon_linha[0] ? afl_syscon_linha : "DESCONHECIDO");
}

static void afl_hw_monta_linha(void)
{
	char modelo[16];
	modelo[0] = 0;
	const char *cell_nm = "90nm", *rsx_nm = "90nm";
	afl_hw_subcode = 0;
	afl_plat_id[0] = 0;
	afl_rsx_rev[0] = 0;
	afl_lv1_ok     = 0;

#ifdef SPOOF_CONSOLEID
	{
		u64 idps0 = eid0_idps[0] ? eid0_idps[0] : IDPS[0];
		if(idps0)
		{
			const u8 reg_b = (u8)((idps0 >> 16) & 0xFFULL);
			const int sub  = (int)(idps0 & 0xFFFFULL);
			if(sub) { afl_hw_subcode = sub; afl_idps_info(sub, reg_b, modelo, &cell_nm, &rsx_nm); }
		}
	}
#endif
	if(!modelo[0])
	{
		u8 idps[16];
		int i, rc = -1;
		for(i = 0; i < 16; i++) idps[i] = 0;
		{ system_call_1(870, (u64)(u32)idps); rc = (int)p1; }
		if(rc == 0 && (idps[6] || idps[7]))
		{
			const int sub = ((int)idps[6] << 8) | (int)idps[7];
			afl_hw_subcode = sub;
			afl_idps_info(sub, idps[5], modelo, &cell_nm, &rsx_nm);
		}
		else if(DUT_REF_TABLE.hw_subcode > 0)
		{
			afl_hw_subcode = DUT_REF_TABLE.hw_subcode;
			afl_idps_info(DUT_REF_TABLE.hw_subcode, 0, modelo, &cell_nm, &rsx_nm);
		}
	}

	/* V5.1.5 r4: Leitura LV1 100% somente-leitura e estritamente validada.
	   Se RSX via LV1 nao validar (HEN, syscalls off ou falha), exibe somente "RSX" sem litografia
	   (exceto se o usuario definir override manual rsx= em arquivo). */
	if(afl_lv1_le_plat_id(afl_hw_subcode, afl_plat_id, (int)sizeof(afl_plat_id)))
		afl_lv1_ok |= 1U;
	{
		const char *lv1_nm = NULL;
		if(afl_rsx_detecta_hvlog(&lv1_nm, afl_rsx_rev, (int)sizeof(afl_rsx_rev)) && lv1_nm)
		{
			rsx_nm = lv1_nm;
			afl_lv1_ok |= 2U;
		}
	}

	/* Override manual explicito em arquivo (rsx=40nm / rsx=65nm) sempre tem prioridade maxima */
	char rsx_ov[12]; rsx_ov[0] = 0;
	afl_rsx_override_arq(AFL_DIR "/SYSCON_DUT_TABLES.txt", rsx_ov, (int)sizeof(rsx_ov));
	if(!rsx_ov[0]) afl_rsx_override_arq(AFL_PRESETS_ARQ, rsx_ov, (int)sizeof(rsx_ov));
	if(!rsx_ov[0]) afl_rsx_override_arq(AFL_ALVOS_ARQ, rsx_ov, (int)sizeof(rsx_ov));
	if(rsx_ov[0]) rsx_nm = rsx_ov;

	const int rsx_nm_confirmado = ((afl_lv1_ok & 2U) || rsx_ov[0]) ? 1 : 0;
	const char *placa = DUT_REF_TABLE.placa[0] ? DUT_REF_TABLE.placa : "COK-001";
	afl_lit_digitos(afl_cell_nm, (int)sizeof(afl_cell_nm), cell_nm);
	afl_rsx_nm_num = (u8)afl_ui_nm_int(rsx_nm, 90);
	if(rsx_nm_confirmado)
		afl_lit_digitos(afl_rsx_nm, (int)sizeof(afl_rsx_nm), rsx_nm);
	else
		afl_rsx_nm[0] = 0; /* exibe somente "RSX" sem litografia */

	char pl_ui[14]; int j = 0;
	for(const char *q = placa; *q && j < (int)sizeof(pl_ui) - 1; q++)
		if(*q != '-' && *q != ' ') pl_ui[j++] = *q;
	pl_ui[j] = 0;
	const char *pl_tag = afl_plat_id[0] ? afl_plat_id : (pl_ui[0] ? pl_ui : "COK001");
	snprintf(afl_hw_pl, sizeof(afl_hw_pl), "%s", pl_tag);

	if(afl_rsx_rev[0])
		snprintf(afl_hw_ui, sizeof(afl_hw_ui), "CEL%s/RSX%s - %s %s", afl_cell_nm, afl_rsx_nm, pl_tag, afl_rsx_rev);
	else
		snprintf(afl_hw_ui, sizeof(afl_hw_ui), "CEL%s/RSX%s - %s", afl_cell_nm, afl_rsx_nm, pl_tag);

	char mod_limpo[16]; int mi_m = 0;
	for(const char *q = modelo; *q && mi_m < (int)sizeof(mod_limpo) - 1; q++)
		if(*q != '-' && *q != ' ') mod_limpo[mi_m++] = *q;
	mod_limpo[mi_m] = 0;
	if(mod_limpo[0])
	{
		snprintf(afl_hw_mod, sizeof(afl_hw_mod), "%s", mod_limpo);
		if(afl_rsx_rev[0])
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s - %s (%s) - RSX (%s %s)", modelo, placa, cell_nm, rsx_nm, afl_rsx_rev);
		else if(rsx_nm_confirmado)
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s - %s (%s) - RSX (%s)", modelo, placa, cell_nm, rsx_nm);
		else
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s - %s (%s) - RSX", modelo, placa, cell_nm);
		snprintf(afl_hw_curto, sizeof(afl_hw_curto), "%s/%s", mod_limpo, pl_tag);
	}
	else
	{
		strcopy(afl_hw_mod, "PS3");
		if(afl_rsx_rev[0])
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s (%s) - RSX (%s %s)", placa, cell_nm, rsx_nm, afl_rsx_rev);
		else if(rsx_nm_confirmado)
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s (%s) - RSX (%s)", placa, cell_nm, rsx_nm);
		else
			snprintf(afl_hw_linha, sizeof(afl_hw_linha), "%s (%s) - RSX", placa, cell_nm);
		snprintf(afl_hw_curto, sizeof(afl_hw_curto), "%s", pl_tag);
	}
	afl_syscon_detecta();
	if(afl_hw_subcode >= 0x0008 && afl_hw_subcode <= 0x0014) { afl_sb_ok = -1; afl_sb_c100 = 0; }
}

/* Reposicionamento imediato global na volta de Manual/SYSCON/PS2 -> AutoFan (alta ou baixa rotacao, estilo boot morno) */
static int afl_pwm_retorno_imediato(double t1, double t2, double sb_d, double a_xmb,
                                    double a1, double a2, int ig, int fanmin, int fanmax)
{
	int p_anc = 72;
	int p_ret;
	double tmax = (t1 > t2) ? t1 : t2;
	double e_max = ((t1 - a1) >= (t2 - a2)) ? (t1 - a1) : (t2 - a2);

	if(DUT_REF_TABLE.n_passos >= 3)
	{
		if(DUT_REF_TABLE.p[2].duty_pwm >= MIN_FANSPEED_8BIT && DUT_REF_TABLE.p[2].duty_pwm <= 85)
			p_anc = DUT_REF_TABLE.p[2].duty_pwm;
		else
		{
			int i;
			for(i = 0; i < DUT_REF_TABLE.n_passos - 1; i++)
			{
				if(DUT_REF_TABLE.p[i].duty_pwm >= 70) { p_anc = DUT_REF_TABLE.p[i].duty_pwm; break; }
			}
		}
	}
	p_anc = dkiss_clamp_i(p_anc, fanmin, fanmax);

	if(sb_d >= 20.0)
	{
		double u = dkiss_clamp_d((sb_d - (a_xmb - 34.0)) / 20.0, 0.0, 1.0);
		p_ret = dkiss_round_i((double)fanmin + (double)(p_anc - fanmin) * dkiss_pow065(u));
	}
	else
	{
		double u = dkiss_clamp_d((tmax - (a_xmb - 20.0)) / 20.0, 0.0, 1.0);
		p_ret = dkiss_round_i((double)fanmin + (double)(p_anc - fanmin) * dkiss_pow065(u));
	}

	if(e_max > 0.0)
	{
		int p_hot = p_anc + dkiss_round_i(e_max * 6.0);
		if(p_hot > p_ret) p_ret = p_hot;
	}
	else if(!ig && e_max <= -1.0)
	{
		double da = a_xmb - afl_kiss.xmb_eq_alvo;
		if(da < 0.0) da = -da;
		if(afl_kiss.xmb_eq_pwm >= fanmin && afl_kiss.xmb_eq_pwm <= fanmax && da <= 1.0)
		{
			if(afl_kiss.xmb_eq_pwm < p_ret) p_ret = afl_kiss.xmb_eq_pwm;
		}
		else if(e_max <= -2.0)
		{
			int p_xmb_cap = dkiss_clamp_i(p_anc - 6, fanmin, p_anc);
			if(p_ret > p_xmb_cap) p_ret = p_xmb_cap;
		}
	}

	return dkiss_clamp_i(p_ret, fanmin, fanmax);
}


static void afl_passo_1(void)
{
	if(afl_salvando) return; // setup.h salvando/lendo wm_config: pula esta passada e le limpa na proxima
	char ev[220];
	if(!afl_ini)
	{
		afl_ini = 1;
		cellFsMkdir("/dev_hdd0/plugins", DMODE); cellFsMkdir(AFL_DIR, DMODE);
		afl_engine_sync_flags();
		dfan_kiss_init(&afl_kiss);
		dfan_purge_init(&afl_pg);
		afl_pat_guarda_init(&afl_pat_gd);
		afl_soak_init(&afl_soak);
		afl_piso_init(&afl_piso_st);
		afl_alvo_var_init(&afl_av_st);
#ifdef OVERCLOCKING
		afl_clk_inicializa();
#endif
		afl_soak_pct = -1;
		afl_fan_delta_c10 = AFL_DELTA_NA;
		dfan_emg_init(&afl_emg_st); afl_emg_st_ini = 1;
		afl_diag_carrega();
		if(!afl_diag_sess_base) { afl_diag_sess_base = 1; afl_diag_inc_now("BASE", AFL_DM_SESSAO); }
		if(afl_emerg_boot_desarm)
		{
			afl_emerg_boot_desarm = 0;
			afl_diag_ev('-', dfan_emerg_nome((int)afl_emerg_idx), "EMG_TESTE_AUTO_OFF", "boot restaurou emergencia 80/83C producao", 2);
			afl_presets_grava();
		}
		afl_engine_ant = afl_engine_idx;
		sdut_inicializa();
		afl_hw_monta_linha();
		if(afl_limpo_boot)
		{
			afl_presets_fabrica(1);
			const int pd_i = afl_presets_padrao_idx();
			afl_xmb_c100       = afl_presets[pd_i].xmb_c100;
			afl_cell_c100      = afl_presets[pd_i].cell_c100;
			afl_rsx_c100       = afl_presets[pd_i].rsx_c100;
			afl_tol_c100       = afl_presets[pd_i].tol_c100;
			afl_boost_max_c100 = afl_presets[pd_i].boost_c100;
			afl_purge_jogo_s   = afl_presets[pd_i].purge_jogo_s;
			afl_purge_xmb_s    = afl_presets[pd_i].purge_xmb_s;
			afl_perfil_ui      = (u8)(pd_i + 1);
			afl_limpo_boot     = 0;
		}
		/* Fase 2A: sincroniza Modo PS2 com SYSCON/DUT/SB respeitando afl_ps2_modo (0=Auto, 1=Manual, 2=SYSCON) */
		{
			u16 ps2_dut = afl_ps2_calc_c100();
			afl_ps2_sessao_c100 = ps2_dut;
			afl_ps2_auto_ref_c100 = ps2_dut;
			if(dfan_engine_count() <= 0 && afl_ps2_modo == AFL_PS2_MODO_AUTO)
				afl_ps2_modo = AFL_PS2_MODO_MANUAL;
			afl_ps2_manual = (afl_ps2_modo == AFL_PS2_MODO_MANUAL) ? 1 : 0;
			if(afl_ps2_modo == AFL_PS2_MODO_AUTO)
			{
				afl_ps2_c100 = ps2_dut;
				webman_config->ps2_rate = (u8)((ps2_dut + 50U) / 100U);
			}
			else if(afl_ps2_c100 < AFL_PS2_MIN_C100)
			{
				afl_ps2_c100 = (dfan_engine_count() <= 0) ? AFL_PS2_MAN_DEF_C100 : ps2_dut;
				webman_config->ps2_rate = (u8)((afl_ps2_c100 + 50U) / 100U);
			}
		}
		afl_perfil_le_dados();
		afl_log_ativo_ant = afl_log_ativo();
		if(afl_log_ativo())
		{
			afl_log_arquiva();
			afl_log_cabecalho((afl_up_s() < 120) ? "BOOT" : "WEBMAN REINICIADO");
			{
				char sd_msg[192];
				sdut_resumo_txt(&DUT_REF_TABLE, sd_msg, (int)sizeof(sd_msg));
				afl_ev(sd_msg);
				if(afl_lv1_ok)
					snprintf(ev, sizeof(ev), "HARDWARE: %s | LV1=OK (plat=%s rsx=%s%s%s)", afl_hw_linha,
					         afl_plat_id[0] ? afl_plat_id : "IDPS",
					         (afl_lv1_ok & 2U) ? afl_rsx_nm : "IDPS",
					         (afl_lv1_ok & 2U) ? "nm " : "",
					         (afl_lv1_ok & 2U) ? afl_rsx_rev : "");
				else
					snprintf(ev, sizeof(ev), "HARDWARE: %s | LV1=IDPS_ONLY", afl_hw_linha);
				afl_ev(ev);
				if(afl_syscon_dbg[0]) afl_ev(afl_syscon_dbg);
			}
			snprintf(ev, sizeof(ev), "ENGINE: Dtools AutoFan %s (r18 | sha=%s | total=%i)", dfan_engine_nome((int)afl_engine_idx), AFL_BUILD_SHA, dfan_engine_count());
			afl_ev(ev);
		}
		else
		{
			afl_log_zera_ram();
		}
		old_fan = 0;
		if(get_fan_policy_offset && !is_ingame_first_15_seconds())
		{
			u8 st_b = 0, md_b = 0, sp_b = 0, un_b = 0;
			sys_sm_get_fan_policy(0, &st_b, &md_b, &sp_b, &un_b);
			if(sp_b >= MIN_FANSPEED_8BIT && sp_b <= AFL_EMG_TETO_PWM) old_fan = sp_b;
		}
		afl_tb_prev = afl_tb_now();
	}
	{
		const u8 log_on = afl_log_ativo();
		if(log_on != afl_log_ativo_ant)
		{
			afl_log_zera_ram();
			if(log_on)
			{
				cellFsMkdir("/dev_hdd0/plugins", DMODE); cellFsMkdir(AFL_DIR, DMODE);
				afl_log_arquiva();
				afl_log_cabecalho(afl_emerg_log ? "EMERGENCIA (log ativado automatico)" : "LOGS ATIVADOS");
				afl_tb_prev = afl_tb_now();
				afl_cfg_mudou = 0;
			}
			afl_log_ativo_ant = log_on;
		}
	}
	afl_n++;
	/* Relogio real permanente no Guarda */
	const u32 dt_ms = afl_dt_ms();

	double t1, t2; afl_leitura(&t1, &t2);
	/* Tendencia independente do Guarda (~15 s) para engines com DFAN_EF_GD_TREND */
	{
		afl_gd_tc[afl_gd_idx] = t1; afl_gd_tr[afl_gd_idx] = t2;
		afl_gd_idx = (u8)((afl_gd_idx + 1U) & 15U);
		if(afl_gd_cnt < 16U) afl_gd_cnt++;
		if(afl_gd_cnt >= 4U)
		{
			const u8 oi = (u8)((afl_gd_idx - afl_gd_cnt + 16U) & 15U);
			const double dts = (double)(afl_gd_cnt - 1U);
			afl_gd_vc = (t1 - afl_gd_tc[oi]) * (60.0 / dts);
			afl_gd_vr = (t2 - afl_gd_tr[oi]) * (60.0 / dts);
		}
	}
	const double tmax = (t1 > t2) ? t1 : t2;
	const u8 p2 = (fan_ps2_mode || ps2_classic_mounted) ? 1 : 0;
	if(!afl_boot_frio && afl_up_s() <= 60U && t2 > 20.0 && t2 < 52.0) afl_boot_frio = 1;
	const u8 ig = (IS_INGAME && !p2) ? 1 : 0;

	// cena
	if(afl_p2 >= 0 && p2 != afl_p2)
	{
		if(afl_log_ativo())
		{
			if(p2)
			{
				char sb_l[12];
				if(afl_sb_c100 > 0) afl_fmt_c100(sb_l, afl_sb_c100); else strcopy(sb_l, "--");
				if(afl_ps2_modo == AFL_PS2_MODO_SYSCON)
				{
					snprintf(ev, sizeof(ev), "MODO PS2 LIGADO: SYSCON (tabela interna | SB %s) | CPU %i RSX %i C", sb_l, (int)t1, (int)t2);
					afl_ev(ev);
				}
				else
				{
					u8 us = 0; u16 c_ps2 = afl_ps2_calc_c100_ex(&us);
					u16 a_ps2 = (afl_ps2_aplicado_c100 >= AFL_PS2_MIN_C100) ? afl_ps2_aplicado_c100
						: ((afl_ps2_c100 >= AFL_PS2_MIN_C100) ? afl_ps2_c100 : c_ps2);
					const char *m_tag = (afl_ps2_modo == AFL_PS2_MODO_AUTO) ? "auto" : "manual";
					char p2a_s[12], p2c_s[12];
					afl_fmt_c10(p2a_s, a_ps2); afl_fmt_c10(p2c_s, c_ps2);
					snprintf(ev, sizeof(ev), "MODO PS2 LIGADO: fan %s%% (PWM %u | %s | calc %s%% via %s | SB %s) | CPU %i RSX %i C",
						p2a_s, (unsigned)afl_pct_c100_to_pwm(a_ps2), m_tag, p2c_s, us ? "XMB+SB" : "DUT+SB", sb_l, (int)t1, (int)t2);
					afl_ev(ev);
					if(afl_ps2_modo == AFL_PS2_MODO_MANUAL && dfan_engine_count() > 0 && a_ps2 < AFL_PS2_WARN_C100 && a_ps2 < c_ps2)
					{
						char msg_w[96];
						snprintf(msg_w, sizeof(msg_w), "AVISO PS2: %s%% abaixo do recomendado (%s%%)", p2a_s, p2c_s);
						show_msg(msg_w);
					}
				}
			}
			else afl_ev("MODO PS2 DESLIGADO");
		}
		#ifdef OVERCLOCKING
		if(p2 && webman_config->fa2_clkj && !pergame_overclocking) afl_clk_cena("PS2", "modo PS2", 0);
		if(!p2) { afl_clk_key[0] = 0; afl_clk_wd_zera(); }
		#endif
	}
	if(afl_ig >= 0 && ig != afl_ig)
	{
		if(ig)
		{
			if(afl_log_ativo())
			{
				int r = 0, v = 0; get_game_info();
				#ifdef OVERCLOCKING
				r = get_rsxclock(GPU_CORE_CLOCK); v = get_rsxclock(GPU_VRAM_CLOCK);
				#endif
				const char *gid = *afl_clk_key ? afl_clk_key : (*_game_TitleID ? _game_TitleID : "?");
				char nm[64];
				afl_limpa(afl_id_ev, sizeof(afl_id_ev), gid);
				afl_limpa(nm, sizeof(nm), _game_Title);
				if(*nm)
					snprintf(ev, sizeof(ev), "JOGO INICIOU: %s (%s) | gpu %i vram %i MHz", afl_id_ev, nm, r, v);
				else
					snprintf(ev, sizeof(ev), "JOGO INICIOU: %s | gpu %i vram %i MHz", afl_id_ev, r, v);
				afl_ev(ev);
			}
		}
		else
		{
			if(afl_log_ativo()) afl_ev("VOLTOU PARA XMB");
			if(!p2) afl_clk_key[0] = 0;
			afl_id_ev[0] = 0;
		}
		afl_cena_n = 0;
		afl_eq_n = 0; afl_peq = -1.0;
		afl_clk_wd_zera();
	}
	afl_ig = (s8)ig; afl_p2 = (s8)p2; if(afl_cena_n < 60000) afl_cena_n++;
	afl_sb_atualiza(ig, p2);
	if(afl_log_ativo() && ig && (afl_cena_n <= AFL_P(10)))
	{
		if(!*_game_TitleID) get_game_info();
		const char *gid = *afl_clk_key ? afl_clk_key : _game_TitleID;
		if(*gid && strcmp(gid, afl_id_ev))
		{
			char nm[64];
			afl_limpa(afl_id_ev, sizeof(afl_id_ev), gid);
			afl_limpa(nm, sizeof(nm), _game_Title);
			if(*nm) snprintf(ev, sizeof(ev), "JOGO ID: %s (%s)", afl_id_ev, nm);
			else    snprintf(ev, sizeof(ev), "JOGO ID: %s", afl_id_ev);
			afl_ev(ev);
		}
	}
	const u8 cfg_salvou = afl_cfg_mudou ? 1 : 0;
	if(afl_cfg_mudou) { afl_cfg_mudou = 0; afl_pat_gd.autoriza_ticks = 2; afl_emg_st.prev_ok = 0; afl_emg_st.glitch_prev = 0; afl_clk_wd_zera(); if(afl_log_ativo()) afl_log_cabecalho("CONFIG ALTERADA (pagina salva)"); }
	afl_clk_watchdog(ig, p2);
	if(afl_ac_ant && (afl_cell_c100 < afl_ac_ant || afl_rsx_c100 < afl_ar_ant || afl_xmb_c100 < afl_ax_ant))
	{
		int drop = 0, d_tmp;
		if(afl_cell_c100 < afl_ac_ant) { d_tmp = (int)afl_ac_ant - (int)afl_cell_c100; if(d_tmp > drop) drop = d_tmp; }
		if(afl_rsx_c100  < afl_ar_ant) { d_tmp = (int)afl_ar_ant - (int)afl_rsx_c100;  if(d_tmp > drop) drop = d_tmp; }
		if(afl_xmb_c100  < afl_ax_ant) { d_tmp = (int)afl_ax_ant - (int)afl_xmb_c100;  if(d_tmp > drop) drop = d_tmp; }
		/* 60 s ate 2.00 C de queda, escalando ate 180 s para quedas >= 6.00 C */
		{
			int car_s = 60 + ((drop > 200) ? (((drop - 200) * 30) / 100) : 0);
			if(car_s > 180) car_s = 180;
			if(car_s > (int)afl_emg_alv_car) afl_emg_alv_car = (u16)car_s;
		}
	}
	if(afl_ac_ant && (afl_cell_c100 != afl_ac_ant || afl_rsx_c100 != afl_ar_ant || afl_xmb_c100 != afl_ax_ant || afl_tol_c100 != afl_tl_ant))
	{
		int p_rst = old_fan ? (int)old_fan : afl_kiss.pwm_cur;
		if(afl_pg.ativo)
		{
			p_rst = afl_pg.pwm_retorno;
			if(p_rst >= MIN_FANSPEED_8BIT && p_rst != (int)old_fan) set_fan_speed((u8)p_rst);
		}
		dfan_purge_sync_cena(&afl_pg, (int)ig);
		dfan_kiss_reset_fresco(&afl_kiss, p_rst);
		afl_pat_gd.autoriza_ticks = 2;
		{
			char da[80], c1[10], r1[10], x1[10], t1s[10];
			afl_fmt_c100(c1, afl_cell_c100); afl_fmt_c100(r1, afl_rsx_c100);
			afl_fmt_c100(x1, afl_xmb_c100);  afl_fmt_c100(t1s, afl_tol_c100);
			snprintf(da, sizeof(da), "X=%s C=%s R=%s T=%s", x1, c1, r1, t1s);
			afl_diag_ev('A', dfan_engine_count() > 0 ? dfan_engine_nome((int)afl_engine_idx) : "BASE", "ALVO_CHG", da, 1);
		}
		afl_ui_cena.emerg_fator_min_c100 = 0; afl_ui_cena.emerg_fator_max_c100 = 0;
		if(afl_ui_cena.guarda_resets < 65000U) afl_ui_cena.guarda_resets++;
		if(afl_log_ativo())
		{
			char c0[10], c1[10], r0[10], r1[10], x0[10], x1[10], t0[10], t1s[10];
			afl_fmt_c100(c0, afl_ac_ant); afl_fmt_c100(c1, afl_cell_c100);
			afl_fmt_c100(r0, afl_ar_ant); afl_fmt_c100(r1, afl_rsx_c100);
			afl_fmt_c100(x0, afl_ax_ant); afl_fmt_c100(x1, afl_xmb_c100);
			afl_fmt_c100(t0, afl_tl_ant); afl_fmt_c100(t1s, afl_tol_c100);
			snprintf(ev, sizeof(ev), "ALVO ALTERADO: cell %s->%s | rsx %s->%s | xmb %s->%s | tol %s->%s",
				c0, c1, r0, r1, x0, x1, t0, t1s);
			afl_ev(ev);
		}
	}
	afl_ac_ant = afl_cell_c100; afl_ar_ant = afl_rsx_c100; afl_ax_ant = afl_xmb_c100; afl_tl_ant = afl_tol_c100;
	/* Fase 6: emergencia unificada (E00/E10) executa para AutoFan, Manual, SYSCON e 0-engines abaixo */
	if(afl_clk_lock_xmb_t > 0 && !ig && !p2)
	{
		if(--afl_clk_lock_xmb_t == 0) cellFsUnlink(AFL_CLK_LOCK_FILE);
	}
	afl_trava_alvo_xmb();
	if(dfan_engine_count() <= 0 && webman_config->fanc && max_temp)
	{
		webman_config->fanc = DISABLED;
		max_temp = 0;
		restore_fan(SYSCON_MODE);
	}
	char modo = p2 ? 'P' : (!webman_config->fanc ? 'S' : ((max_temp && dfan_engine_count() > 0) ? 'A' : 'M'));
	/* Retorno do modo SYSCON (original): rele PWM real do hardware antes do reposicionamento imediato */
	if(afl_modo_ant == 'S' && modo != 'S')
	{
		if(get_fan_policy_offset && !is_ingame_first_15_seconds())
		{
			u8 st = 0, md = 0, sp = 0, un = 0;
			sys_sm_get_fan_policy(0, &st, &md, &sp, &un);
			if(sp >= MIN_FANSPEED_8BIT) old_fan = sp;
		}
	}
	/* Retorno global de Manual / SYSCON / PS2 -> AutoFan: troca rotacao na hora (alta ou baixa), estilo boot morno */
	if((afl_modo_ant == 'S' || afl_modo_ant == 'M' || afl_modo_ant == 'P') && modo == 'A')
	{
		const double sb_ret = (afl_sb_ok > 0 && afl_sb_c100 > 0) ? ((double)afl_sb_c100 / 100.0) : 0.0;
		const double ax_ret = (double)afl_xmb_c100 / 100.0;
		const double a1_ret = ig ? ((double)afl_cell_c100 / 100.0) : ax_ret;
		const double a2_ret = ig ? ((double)afl_rsx_c100  / 100.0) : ax_ret;
		const int pwm_ant = (int)old_fan;
		int p_ret;
		if(afl_modo_ant == 'S') dfan_kiss_init(&afl_kiss);
		dfan_kiss_limites(&afl_kiss, webman_config->minfan, webman_config->maxfan);
		p_ret = afl_pwm_retorno_imediato(t1, t2, sb_ret, ax_ret, a1_ret, a2_ret, (int)ig, afl_kiss.fanmin, afl_kiss.fanmax);
		if(p_ret != (int)old_fan || !old_fan)
		{
			set_fan_speed((u8)p_ret);
			old_fan = (u8)p_ret;
		}
		dfan_purge_sync_cena(&afl_pg, (int)ig);
		dfan_kiss_reset_fresco(&afl_kiss, p_ret);
		if(sb_ret >= 20.0)
		{
			double u_sb = dkiss_clamp_d((sb_ret - (ax_ret - 34.0)) / 20.0, 0.0, 1.0);
			afl_kiss.sb_boot_ok = 1;
			afl_kiss.cold_scale = DKISS_COLD_SC_COLD + (DKISS_COLD_SC_WARM - DKISS_COLD_SC_COLD) * u_sb;
		}
		if(afl_ui_cena.guarda_resets < 65000U) afl_ui_cena.guarda_resets++;
		if(afl_log_ativo())
		{
			char p0s[12], p1s[12], sbs[16];
			afl_dec(p0s, (double)pwm_ant * 100.0 / 255.0, 2);
			afl_dec(p1s, (double)p_ret   * 100.0 / 255.0, 2);
			if(sb_ret >= 20.0) afl_dec(sbs, sb_ret, 2); else strcopy(sbs, "--");
			snprintf(ev, sizeof(ev), "RETORNO RAPIDO %c -> A: pwm %i (%s%%) -> %i (%s%%) | SB %s C",
				afl_modo_ant, pwm_ant, p0s, p_ret, p1s, sbs);
			afl_ev(ev);
		}
	}
	if(afl_modo_ant && modo != afl_modo_ant)
	{
		char ps[12], dm[48]; afl_dec(ps, (double)old_fan * 100.0 / 255.0, 2);
		if(modo == 'A') afl_pat_gd.autoriza_ticks = 2;
		snprintf(dm, sizeof(dm), "%c->%c pwm=%i(%s%%)", afl_modo_ant, modo, (int)old_fan, ps);
		afl_diag_ev(modo, (modo == 'A' && dfan_engine_count() > 0) ? dfan_engine_nome((int)afl_engine_idx) : "BASE", "MODO_CHG", dm, 2);
		if(afl_log_ativo())
		{
			snprintf(ev, sizeof(ev), "MODO ALTERADO: %c -> %c | pwm %i (%s%%)", afl_modo_ant, modo, (int)old_fan, ps);
			afl_ev(ev);
		}
	}
	afl_modo_ant = modo;
	const double a1 = ig ? ((double)afl_cell_c100 / 100.0) : ((double)afl_xmb_c100 / 100.0);
	const double a2 = ig ? ((double)afl_rsx_c100  / 100.0) : ((double)afl_xmb_c100 / 100.0);
	const double tol_d = (double)afl_tol_c100 / 100.0;
	/* Boot quente (ex.: PS3HEN apos minutos no SYSCON): evita vale no 1o tick e falso ACIMA_FAIXA < 80 C */
	if(afl_n == 1U && modo == 'A' && afl_sem < 2 && (t1 > a1 + tol_d || t2 > a2 + tol_d))
	{
		if(tmax < ((double)afl_emerg_temp_c100 / 100.0) && afl_emg_alv_car < 60U)
			afl_emg_alv_car = 60U;
		if(!old_fan)
		{
			int p_ini_hot = afl_dut_anc_pwm();
			if(p_ini_hot >= (int)MIN_FANSPEED_8BIT && p_ini_hot <= AFL_EMG_TETO_PWM)
			{
				old_fan = (u8)p_ini_hot;
				afl_pat_gd.autoriza_ticks = 2;
			}
		}
	}
	char cur_mot = '-';
	afl_pwm_req = -1;
	double emg_e = 0.0, emg_v = 0.0;
	{
		afl_engine_sync_flags();
		if(afl_engine_ant != 0xFF && afl_engine_idx != afl_engine_ant)
		{
			int p_base = old_fan ? (int)old_fan : afl_kiss.fanmin;
			if(afl_pg.ativo)
			{
				p_base = afl_pg.pwm_retorno;
				if(p_base >= MIN_FANSPEED_8BIT && p_base != (int)old_fan) set_fan_speed((u8)p_base);
			}
			dfan_purge_sync_cena(&afl_pg, (int)ig);
			dfan_kiss_reset_fresco(&afl_kiss, p_base);
			afl_ui_cena.emerg_fator_min_c100 = 0; afl_ui_cena.emerg_fator_max_c100 = 0;
			if(afl_ui_cena.guarda_resets < 65000U) afl_ui_cena.guarda_resets++;
			afl_pat_gd.autoriza_ticks = 2;
			{
				char de[48];
				snprintf(de, sizeof(de), "%s->%s", dfan_engine_nome((int)afl_engine_ant), dfan_engine_nome((int)afl_engine_idx));
				afl_diag_ev(modo, dfan_engine_nome((int)afl_engine_idx), "ENG_CHG", de, 2);
				afl_diag_salva(1);
			}
			if(afl_log_ativo())
			{
				snprintf(ev, sizeof(ev), "ENGINE TROCADO: %s -> %s", dfan_engine_nome((int)afl_engine_ant), dfan_engine_nome((int)afl_engine_idx));
				afl_ev(ev);
			}
		}
		afl_engine_ant = afl_engine_idx;
	}
	if(modo == 'A')
	{
		const double sb_d = (afl_sb_ok > 0 && afl_sb_c100 > 0) ? ((double)afl_sb_c100 / 100.0) : 0.0;
		int pwm = old_fan ? old_fan : DKISS_PMIN_DEF;
		int atual = pwm;
		double a1_eff = a1, a2_eff = a2, r60r_ps2 = 0.0;
		int xmb_calma_ps2 = 0;
		{
			int fez_reset = 0;
			dfan_step_in_t sin;
			dfan_kiss_limites(&afl_kiss, webman_config->minfan, webman_config->maxfan);
			{
				int p_modo = (int)afl_piso_modo;
				if(p_modo == (int)AFL_PISO_MODO_BOOST && !dfan_engine_tem_boost((int)afl_engine_idx)) p_modo = (int)AFL_PISO_MODO_SB_C2;
				int p_ref_pwm = (int)afl_pct_c100_to_pwm(afl_piso_c100);
				int p_dyn = afl_piso_passo(&afl_piso_st, p_modo, p_ref_pwm, &afl_soak, (int)min_fan_speed, AFL_EMG_TETO_PWM, (int)ig, (unsigned int)dt_ms);
				if(p_dyn > afl_kiss.fanmin && p_dyn <= afl_kiss.fanmax) afl_kiss.fanmin = p_dyn;
				afl_piso_eff_pwm = (u8)afl_kiss.fanmin;
			}
			atual = old_fan ? old_fan : afl_kiss.fanmin;
			sin.tc = t1; sin.tr = t2; sin.sb_c = sb_d; sin.pwm_hw = atual;
			{
				double ax_v = (double)afl_xmb_c100  / 100.0;
				double ac_v = (double)afl_cell_c100 / 100.0;
				double ar_v = (double)afl_rsx_c100  / 100.0;
				const int inibe_v515 = dfan_engine_tem_boost((int)afl_engine_idx) ? 1 : 0;
				afl_alvo_var_passo(&afl_av_st, afl_alvo_var ? 1 : 0, inibe_v515, &afl_soak, (int)ig,
				                   (dt_ms > 0U) ? (unsigned int)dt_ms : 1000U,
				                   ax_v, ac_v, ar_v, &sin.a_xmb, &sin.a_cell, &sin.a_rsx);
				/* Teto global de entrada (alvo + bias <= AFL_ALVO_MAX = 72.00 C): impede loop no resgate 80C */
				{
					const dfan_p8_cfg_t *pc_b = dfan_engine_is_p8((int)afl_engine_idx) ? dfan_p8_cfg_get((int)afl_engine_idx) : (const dfan_p8_cfg_t *)0;
					const double b_pos = (pc_b && pc_b->bias_c100 > 0) ? ((double)pc_b->bias_c100 * 0.01) : 0.0;
					const double teto_a = (double)AFL_ALVO_MAX - b_pos;
					if(sin.a_xmb  > teto_a) sin.a_xmb  = teto_a;
					if(sin.a_cell > teto_a) sin.a_cell = teto_a;
					if(sin.a_rsx  > teto_a) sin.a_rsx  = teto_a;
				}
			}
			sin.tol = tol_d; sin.em_jogo = (int)ig;
			sin.purge_en = afl_kiss_purge ? 1 : 0;
			sin.to_jogo_s = (int)afl_purge_jogo_s;
			sin.to_xmb_s  = (int)afl_purge_xmb_s;
			sin.dt_ms = (dt_ms > 0U) ? (unsigned int)dt_ms : 1000U;
			sin.boost_max = (double)afl_boost_max_c100 / 100.0;
			if(afl_engine_idx < 32 && !afl_diag_sess_eng[afl_engine_idx])
			{
				afl_diag_sess_eng[afl_engine_idx] = 1;
				afl_diag_inc_now(dfan_engine_nome((int)afl_engine_idx), AFL_DM_SESSAO);
			}
			const u8 pg_estava_ativo = afl_pg.ativo ? 1 : 0;
			const u8 piso_subiu = (atual < afl_kiss.fanmin) ? 1 : 0;
			pwm = (afl_sem < 2) ? dfan_engine_exec((int)afl_engine_idx, &afl_kiss, &afl_pg, &DUT_REF_TABLE, &sin, &fez_reset) : atual;
			if(fez_reset)
			{
				if(afl_ui_cena.guarda_resets < 65000U) afl_ui_cena.guarda_resets++;
				if(!pg_estava_ativo && afl_up_s() > 30U && afl_pat_gd.autoriza_ticks == 0)
				{
					char dr[48];
					snprintf(dr, sizeof(dr), "reset inesperado (pwm=%i->%i)", atual, pwm);
					afl_diag_inc_now(dfan_engine_nome((int)afl_engine_idx), AFL_DM_RESET_ENG);
					afl_diag_ev('A', dfan_engine_nome((int)afl_engine_idx), "RESET_ENG", dr, 1);
				}
			}
			/* Fase 2B: Guarda de Patamares (P0..P6) + Teto Eletrico Seguro 65.1% (0xA6) no modo Auto */
			if(afl_sem < 2)
			{
				int k_fr = 0, k_to = 0, pat_ac = AFL_PAT_OK;
				const int pat_aut = (fez_reset || afl_kiss.mot == 'P' || pg_estava_ativo || cfg_salvou || piso_subiu || afl_emerg_fan100) ? 1 : 0;
				const int pat_cap = afl_emerg_fan100 ? (int)AFL_MAX_FANSPEED_8BIT : AFL_EMG_TETO_PWM;
				int req_orig = pwm;
				pwm = afl_pat_guarda_passo(&afl_pat_gd, atual, req_orig, (int)min_fan_speed, pat_cap, pat_aut, &k_fr, &k_to, &pat_ac);
				if(pat_ac == AFL_PAT_JUMP_BLOQ || pat_ac == AFL_PAT_FORCE_RESET)
				{
					char dp[80];
					const char *enm = dfan_engine_nome((int)afl_engine_idx);
					afl_diag_inc_now(enm, AFL_DM_PULO);
					snprintf(dp, sizeof(dp), "P%i->P%i req=%i cur=%i -> %i", k_fr, k_to, req_orig, atual, pwm);
					afl_diag_ev('A', enm, "PULO_BLOQ", dp, 1);
					if(afl_log_ativo())
					{
						snprintf(ev, sizeof(ev), "ANOMALIA ENGINE (%s): salto %s", enm, dp);
						afl_ev(ev);
					}
					if(pat_ac == AFL_PAT_FORCE_RESET)
					{
						dfan_kiss_reset_fresco(&afl_kiss, pwm);
						if(afl_ui_cena.guarda_resets < 65000U) afl_ui_cena.guarda_resets++;
						afl_diag_inc_now(enm, AFL_DM_RESET_GD);
						afl_diag_ev('A', enm, "RESET_GD", "3x pulos ilegais seguidos -> reset fresco", 2);
					}
				}
			}
			a1_eff = (afl_kiss.tel_a1_eff > 10.0) ? afl_kiss.tel_a1_eff : a1;
			a2_eff = (afl_kiss.tel_a2_eff > 10.0) ? afl_kiss.tel_a2_eff : a2;
			int emg_gl = 0, emg_pdes = -1;
			double emg_vobs = 0.0;
			const int pwm_ov = afl_emerg_passo(t1, t2, a1_eff, a2_eff, tol_d, pwm, atual, ig, p2, modo, dt_ms, &emg_gl, &emg_vobs, &emg_pdes);
			if(pwm_ov >= 0) pwm = pwm_ov;
			if(pwm < (int)afl_piso_eff_pwm) pwm = (int)afl_piso_eff_pwm;
			if(pwm < (int)min_fan_speed) pwm = (int)min_fan_speed;
			{
				const int teto_eff = afl_emerg_fan100 ? (int)AFL_MAX_FANSPEED_8BIT : AFL_EMG_TETO_PWM;
				if(pwm > teto_eff) pwm = teto_eff;
			}
			afl_pwm_req = (emg_pdes >= 0) ? emg_pdes : pwm;
			if((u8)pwm != old_fan || !old_fan || afl_n == 1U) set_fan_speed((u8)pwm);
			if(afl_sem < 2 && afl_kiss.tel_u_raw >= 0.0)
			{
				double d_pct = (afl_kiss.tel_u_raw - (double)old_fan) * 100.0 / 255.0;
				int d10 = (d_pct >= 0.0) ? (int)(d_pct * 10.0 + 0.5) : (int)(d_pct * 10.0 - 0.5);
				if(d10 > 999) d10 = 999; if(d10 < -999) d10 = -999;
				afl_fan_delta_c10 = (s16)d10;
			}
			else afl_fan_delta_c10 = AFL_DELTA_NA;
			cur_mot = (afl_sem >= 2) ? 'Z' : (afl_emerg_fan100 ? 'M' : afl_kiss.mot);
			emg_e = afl_max_d(t1 - a1, t2 - a2);
			{
				const int usa_gd = dfan_engine_usa_gd_trend((int)afl_engine_idx);
				emg_v = ((t1 - a1) >= (t2 - a2)) ? (usa_gd ? afl_gd_vc : afl_kiss.tel_vc_cpm) : (usa_gd ? afl_gd_vr : afl_kiss.tel_vr_cpm);
			}
			{
				const u8 k_cena = (u8)((afl_kiss.tel_flags >> DKISS_TF_CENA_SHIFT) & DKISS_TF_CENA_MASK);
				max_temp_modo         = (k_cena == AFL_CENA_M1_GAP || k_cena == AFL_CENA_M1_CRUZ) ? 1 : (ig ? 2 : 0);
				max_temp_eff_c100     = (u16)(a1_eff * 100.0 + 0.5);
				max_temp_rsx_eff_c100 = (u16)(a2_eff * 100.0 + 0.5);
				max_temp_eff          = (u8)((max_temp_eff_c100 + 50U) / 100U);
				afl_ui_cena.em_jogo    = ig;
				afl_ui_cena.pre_fase   = (k_cena == AFL_CENA_P1_AQ || k_cena == AFL_CENA_P1_SEG) ? 1 :
				                         ((k_cena == AFL_CENA_P2_AQ || k_cena == AFL_CENA_P2_SEG) ? 2 :
				                         ((k_cena == AFL_CENA_DERIVA) ? 3 : 0));
				afl_ui_cena.cena_id    = ((k_cena >= AFL_CENA_P1_AQ && k_cena <= AFL_CENA_ECO) ||
				                          (k_cena >= AFL_CENA_CH_JOVEM && k_cena <= AFL_CENA_BOOST)) ? k_cena : AFL_CENA_KISS;
			}
			afl_ui_cena.pwm_ref    = (u8)pwm;
			afl_ui_cena.alvo1_c100 = max_temp_eff_c100;
			afl_ui_cena.alvo2_c100 = max_temp_rsx_eff_c100;
			afl_ui_cena.gap_c100   = (s16)afl_arred_i(afl_kiss.tel_e * 100.0);
			afl_ui_cena.dir_ativo  = (s8)afl_kiss.dir;
			afl_ui_cena.rel_max    = 0;
			afl_ui_cena.rel_usado  = 0;
			afl_ui_cena.purge_ativo = (afl_kiss.mot == 'P') ? 1 : 0;
			r60r_ps2      = dfan_engine_usa_gd_trend((int)afl_engine_idx) ? afl_gd_vr : afl_kiss.tel_vr_cpm;
			xmb_calma_ps2 = (!ig && afl_kiss.dir == 0 && !(afl_kiss.tel_flags & 96)) ? 1 : 0;
		}
		/* V14 R7-v10 UI4b: Guarda de pasta RSX ressecada (so avalia em XMB calma, nunca apos jogo PS3)
		   + atualizacao continua de afl_ps2_sessao_c100 em RAM por Alvos + Tol + SB (sem gravar em disco) */
		if(xmb_calma_ps2 && !p2 && t1 >= 52.0 && afl_sem < 2)
		{
			const double r60r_abs = (r60r_ps2 < 0.0) ? -r60r_ps2 : r60r_ps2;
			if(r60r_abs <= 1.0)
			{
				double mp = 0.0;
				if(t2 > t1 + 0.5)
				{
					mp = (t2 - t1 - 0.5) * 0.6;
					if(mp > 2.5) mp = 2.5;
				}
				afl_ps2_pasta_c100 = (u16)(mp * 100.0 + 0.5);
			}
		}
		/* Fase 2A: congela dt_sb e valida equilibrio XMB somente apos 600s (fora de boot frio) */
		if(!ig && !p2 && afl_up_s() >= 600U && afl_kiss.xmb_calm_n >= 45
		   && afl_kiss.xmb_eq_pwm >= 50 && afl_kiss.xmb_eq_temp >= 60.0)
		{
			afl_kiss.xmb_eq_dtsb = (double)afl_ps2_dt_sb_c100() / 100.0;
			afl_kiss.xmb_eq_ok   = 1;
		}
		if(!p2)
		{
			u16 ps2_h = afl_ps2_calc_c100();
			afl_ps2_sessao_c100 = ps2_h;
			afl_ps2_auto_ref_c100 = ps2_h;
			if(afl_ps2_modo == AFL_PS2_MODO_AUTO && dfan_engine_count() > 0)
			{
				afl_ps2_c100 = ps2_h;
				webman_config->ps2_rate = (u8)((ps2_h + 50U) / 100U);
			}
		}
		afl_ui_cena.emerg_estagio    = afl_emg_estagio;
		afl_ui_cena.emerg_fator_c100 = (u16)(afl_emg_fator * 100.0 + 0.5);
		afl_ui_cena.sensor_falha     = (u8)(((afl_f1 > AFL_CARENCIA) ? 1U : 0U) | ((afl_f2 > AFL_CARENCIA) ? 2U : 0U));
		afl_ui_cena.sb_status        = (afl_sb_ok > 0 && afl_sb_c100 > 0) ? ((afl_sb_err >= 2) ? 2U : 1U) : 0U;
		if(!afl_ui_cena.purge_ativo && afl_sem == 0 && afl_up_s() >= 60U && afl_ui_cena.emerg_fator_c100 > 0)
		{
			const u16 fc = afl_ui_cena.emerg_fator_c100;
			if(afl_ui_cena.emerg_fator_min_c100 == 0 || fc < afl_ui_cena.emerg_fator_min_c100) afl_ui_cena.emerg_fator_min_c100 = fc;
			if(fc > afl_ui_cena.emerg_fator_max_c100) afl_ui_cena.emerg_fator_max_c100 = fc;
		}
		if(afl_emg_estagio >= 2)
			afl_ui_cena.cena_id = (afl_emg_flags & AFL_EMG_SENSOR) ? AFL_CENA_SENSOR : AFL_CENA_EMERG;
	}
	else
	{
		int emg_gl = 0, emg_pdes = -1;
		double emg_vobs = 0.0;
		int pwm_hw_cur = (int)old_fan;
		if(modo == 'S' && get_fan_policy_offset && !is_ingame_first_15_seconds())
		{
			u8 st_s = 0, md_s = 0, sp_s = 0, un_s = 0;
			sys_sm_get_fan_policy(0, &st_s, &md_s, &sp_s, &un_s);
			if(sp_s >= MIN_FANSPEED_8BIT) pwm_hw_cur = (int)sp_s;
		}
		int pwm_base_cur = pwm_hw_cur;
		if(modo == 'M' && !afl_base_emg_ativo && webman_config->man_speed >= MIN_FANSPEED_8BIT)
			pwm_base_cur = (int)webman_config->man_speed;
		const int pwm_ov = afl_emerg_passo(t1, t2, a1, a2, tol_d, pwm_base_cur, pwm_hw_cur, ig, p2, modo, dt_ms, &emg_gl, &emg_vobs, &emg_pdes);
		if(pwm_ov >= 0 && !p2)
		{
			int p_ap = (pwm_ov > AFL_EMG_TETO_PWM) ? AFL_EMG_TETO_PWM : ((pwm_ov < (int)MIN_FANSPEED_8BIT) ? (int)MIN_FANSPEED_8BIT : pwm_ov);
			afl_base_emg_ativo = 1;
			if((u8)p_ap != old_fan || !old_fan) set_fan_speed((u8)p_ap);
			cur_mot = 'M';
		}
		afl_pwm_req = (emg_pdes >= 0) ? emg_pdes : (int)old_fan;
		max_temp_eff = 0; max_temp_eff_c100 = 0; max_temp_rsx_eff_c100 = 0; max_temp_modo = 0;
		afl_ui_cena.cena_id = (afl_emg_estagio >= 2) ? ((afl_emg_flags & AFL_EMG_SENSOR) ? AFL_CENA_SENSOR : AFL_CENA_EMERG) : AFL_CENA_OUTRO;
		afl_ui_cena.pre_fase = 0; afl_ui_cena.em_jogo = ig;
		afl_ui_cena.pwm_ref = old_fan;
		afl_ui_cena.emerg_estagio    = afl_emg_estagio;
		afl_ui_cena.emerg_fator_c100 = (u16)(afl_emg_fator * 100.0 + 0.5);
		afl_ui_cena.sensor_falha     = (u8)(((afl_f1 > AFL_CARENCIA) ? 1U : 0U) | ((afl_f2 > AFL_CARENCIA) ? 2U : 0U));
		afl_ui_cena.sb_status        = (afl_sb_ok > 0 && afl_sb_c100 > 0) ? ((afl_sb_err >= 2) ? 2U : 1U) : 0U;
		afl_ui_cena.purge_ativo      = 0;
		afl_fan_delta_c10 = AFL_DELTA_NA;
		emg_e = afl_max_d(t1 - a1, t2 - a2);
		emg_v = emg_vobs;
	}

	if(afl_pf_t < 60000) afl_pf_t++;

	if(afl_log_ativo())
	{
		afl_pwm4[0] = afl_pwm4[1]; afl_pwm4[1] = afl_pwm4[2]; afl_pwm4[2] = afl_pwm4[3]; afl_pwm4[3] = old_fan;
		afl_mot4[0] = afl_mot4[1]; afl_mot4[1] = afl_mot4[2]; afl_mot4[2] = afl_mot4[3]; afl_mot4[3] = cur_mot;
		afl_mot4[4] = 0;
		{ static u8 kc = 0; if(++kc >= AFL_TK) { kc = 0; afl_carga(t2, old_fan); } }
	}
	(void)emg_e; (void)emg_v;

	{
		const unsigned int seg_dt = (dt_ms >= 500U) ? ((unsigned int)(dt_ms + 500U) / 1000U) : 1U;
		afl_diag_tick_uso(&afl_diag, "BASE", seg_dt);
		if(modo == 'A' && dfan_engine_count() > 0) afl_diag_tick_uso(&afl_diag, dfan_engine_nome((int)afl_engine_idx), seg_dt);
		afl_diag_salva(0);
	}
		if(afl_log_ativo() && (++afl_k4 >= AFL_LOG_CADA)) { afl_k4 = 0; afl_linha(t1, t2, a1, a2, modo, dt_ms); }
}

// ---------------------------------------------------------------------------- laco de 1 s
// O poll do webMAN chama afl_passo() a cada ~3 s (fancontrol2.h). O combos.h chama afl_tick() a cada ~300 ms;
// o tick roda uma passada por segundo em media (agenda fixa, sem rajada de recuperacao) e so enquanto o poll do
// fan estiver ativo (chamado nos ultimos 4,5 s).
#define AFL_TEM_TICK 1
static u64 afl_ext_tb = 0, afl_prox_tb = 0;
static void afl_tick(void)
{
#if AFL_TK > 1
	if(!afl_ini || !afl_ext_tb || !afl_tbf) return;
	const u64 now = afl_tb_now();
	if(now - afl_ext_tb > (afl_tbf * 9ULL) / 2ULL) return;                 // fan fora do poll: nao roda sozinho
	if(now < afl_prox_tb) return;
	afl_prox_tb += afl_tbf;                                                  // proxima passada: +1 s
	if(afl_prox_tb < now + (afl_tbf / 2ULL)) afl_prox_tb = now + afl_tbf;    // atrasou > 0,5 s: reancora sem rajada
	afl_passo_1();
#endif
}
static void afl_passo(void)
{
#if AFL_TK > 1
	afl_ext_tb = afl_tb_now();
	if(!afl_ini) { afl_passo_1(); afl_prox_tb = afl_tb_now() + afl_tbf; return; }
	afl_tick();
#else
	afl_passo_1();
#endif
}

static void afl_p8_ref_unused(void)
{
	(void)afl_p8_parse_cfg_buf;
	(void)afl_p8_parse_query;
	(void)afl_emg_rampa_segura;
	(void)afl_p8_ref_unused;
}

