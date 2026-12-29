//combo
#define FAIL_SAFE (1<<0)
#define SHOW_TEMP (1<<1)
#define PREV_GAME (1<<2)
#define NEXT_GAME (1<<3)
#define SHUT_DOWN (1<<4)
#define RESTARTPS (1<<5)
#define UNLOAD_WM (1<<6)
#define MANUALFAN (1<<7)
#define SHOW_IDPS (1<<8)
#define DISABLESH (1<<9)
#define DISABLEFC (1<<10)
#define MINDYNFAN (1<<11)
#define DISACOBRA (1<<12)
#define SYS_ADMIN (1<<13)
#define GOTO_HOME (1<<14)
#define C_FPSINFO (1<<15)

//combo2
#define EXTGAMDAT (1<<0)
#define MOUNTNET0 (1<<1)
#define MOUNTNET1 (1<<2)
#define PS2TOGGLE (1<<3)
#define PS2SWITCH (1<<4)
#define CUSTOMCMB (1<<5)
#define XMLREFRSH (1<<6)
#define UMNT_GAME (1<<7)
#define VIDRECORD (1<<8)
#define PLAY_DISC (1<<9)
#define INSTALPKG (1<<10)

#define C_VSHMENU (1<<11)
#define C_SLAUNCH (1<<12)

#define REBUGMODE (1<<13)
#define NORMAMODE (1<<14)
#define DEBUGMENU (1<<15)

static void afl_alvos_grava(void);

typedef struct {
	u16 cell_c100, rsx_c100, xmb_c100, tol_c100, bm_c100, piso_c100, ps2_c100, man_c100, man_ig_c100, purge_jogo_s, purge_xmb_s;
	u8  ps2_manual, ps2_modo, piso_modo, alvo_var, kiss_purge, engine_idx, fanc, man_speed, gravar_logs, fa2_clkj;
#ifdef OVERCLOCKING
	u8  gc, gv, g1, g2;
#endif
} afl_ant_cfg_t;

static void afl_setup_captura_ant(afl_ant_cfg_t *a)
{
	a->cell_c100   = afl_cell_c100;
	a->rsx_c100    = afl_rsx_c100;
	a->xmb_c100    = afl_xmb_c100;
	a->tol_c100    = afl_tol_c100;
	a->bm_c100     = afl_boost_max_c100;
	a->piso_c100   = afl_piso_c100;
	a->piso_modo   = afl_piso_modo;
	a->alvo_var    = afl_alvo_var;
	a->ps2_c100    = afl_ps2_c100;
	a->ps2_manual  = afl_ps2_manual;
	a->ps2_modo    = afl_ps2_modo;
	a->man_c100    = afl_man_c100;
	a->man_ig_c100  = afl_man_ig_c100;
	a->kiss_purge   = afl_kiss_purge;
	a->purge_jogo_s = afl_purge_jogo_s;
	a->purge_xmb_s  = afl_purge_xmb_s;
	a->engine_idx    = afl_engine_idx;
	a->fanc          = webman_config->fanc;
	a->man_speed     = webman_config->man_speed;
	a->gravar_logs   = afl_gravar_logs;
	a->fa2_clkj      = webman_config->fa2_clkj;
#ifdef OVERCLOCKING
	a->gc = webman_config->gpu_core;  a->gv = webman_config->gpu_vram;
	a->g1 = webman_config->gpu2_core; a->g2 = webman_config->gpu2_vram;
#endif
}

/* Aplica todos os controles do painel #fpan (usado tanto no [Salvar] do painel quanto no Save completo) */
static void afl_setup_aplica_painel(char *param, u8 parcial, const afl_ant_cfg_t *ant)
{
#ifdef OVERCLOCKING
	{
		u16 mhz;
		if(strstr(param, "&gc=")) { mhz = (u16)get_valuen64(param, "&gc="); webman_config->gpu_core  = (u8)(mhz / 50); } else webman_config->gpu_core  = ant->gc;
		if(strstr(param, "&gv=")) { mhz = (u16)get_valuen64(param, "&gv="); webman_config->gpu_vram  = (u8)(mhz / 25); } else webman_config->gpu_vram  = ant->gv;
		if(strstr(param, "&g1=")) { mhz = (u16)get_valuen64(param, "&g1="); webman_config->gpu2_core = (u8)(mhz / 50); } else webman_config->gpu2_core = ant->g1;
		if(strstr(param, "&g2=")) { mhz = (u16)get_valuen64(param, "&g2="); webman_config->gpu2_vram = (u8)(mhz / 25); } else webman_config->gpu2_vram = ant->g2;
		webman_config->fa2_clkj = IS_MARKED("ckj=1"); // ps3-DTOOLS Lite: Clock por jogo (AUTOFAN_CLOCKS.txt)
		if(IS_INGAME)
		{
			if(!afl_clk_pagina_salva())
				set_rsxclocks(webman_config->gpu2_core, webman_config->gpu2_vram);
		}
		else
			set_rsxclocks(webman_config->gpu_core, webman_config->gpu_vram);
	}
#endif
	afl_set_owner(1);
	webman_config->fanc      = IS_UNMARKED("temp=2") ? ENABLED : DISABLED;
	webman_config->dyn_temp  = AFL_ALVO_CELL_PADRAO;
	webman_config->minfan    = AFL_DEFAULT_MIN_FAN;
	webman_config->maxfan    = AFL_DEFAULT_MAX_FAN;
	webman_config->man_speed = 0;
	webman_config->chart     = 0;

	if(strstr(param, "step=")) afl_cell_c100 = afl_parse_param_c100(param, "step=", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, ant->cell_c100);
	else afl_cell_c100 = ((ant->cell_c100 >= AFL_ALVO_MIN_C100) && (ant->cell_c100 <= AFL_ALVO_MAX_C100)) ? ant->cell_c100 : AFL_ALVO_CELL_PADRAO_C100;
	if(strstr(param, "fa2x=")) afl_rsx_c100  = afl_parse_param_c100(param, "fa2x=", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, ant->rsx_c100);
	else afl_rsx_c100  = ((ant->rsx_c100  >= AFL_ALVO_MIN_C100) && (ant->rsx_c100  <= AFL_ALVO_MAX_C100)) ? ant->rsx_c100  : AFL_ALVO_RSX_PADRAO_C100;
	if(strstr(param, "fa2w=")) afl_xmb_c100  = afl_parse_param_c100(param, "fa2w=", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, ant->xmb_c100);
	else afl_xmb_c100  = ((ant->xmb_c100  >= AFL_ALVO_MIN_C100) && (ant->xmb_c100  <= AFL_ALVO_MAX_C100)) ? ant->xmb_c100  : AFL_ALVO_XMB_PADRAO_C100;
	if(strstr(param, "fa2y=")) afl_tol_c100  = afl_parse_param_c100(param, "fa2y=", AFL_TOL_MIN_C100,  AFL_TOL_MAX_C100,  ant->tol_c100);
	else afl_tol_c100  = ((ant->tol_c100  >= AFL_TOL_MIN_C100)  && (ant->tol_c100  <= AFL_TOL_MAX_C100))  ? ant->tol_c100  : AFL_TOL_PADRAO_C100;
	afl_trava_alvo_xmb();
	afl_gravar_logs = IS_MARKED("fa2l=1") ? 1 : 0;
	if(strstr(param, "fa2b=")) afl_boost_max_c100 = afl_parse_param_c100(param, "fa2b=", AFL_BOOST_MAX_ROT_MIN_C100, AFL_BOOST_MAX_ROT_MAX_C100, ant->bm_c100);
	else afl_boost_max_c100 = ((ant->bm_c100 >= AFL_BOOST_MAX_ROT_MIN_C100) && (ant->bm_c100 <= AFL_BOOST_MAX_ROT_MAX_C100)) ? ant->bm_c100 : AFL_BOOST_MAX_ROT_DEF_C100;
	if(webman_config->maxfan >= 26 && afl_boost_max_c100 > (u16)webman_config->maxfan * 100U) afl_boost_max_c100 = (u16)webman_config->maxfan * 100U;
	if(afl_boost_max_c100 < AFL_BOOST_MAX_ROT_MIN_C100) afl_boost_max_c100 = AFL_BOOST_MAX_ROT_MIN_C100;
	if(strstr(param, "fa2pmo=")) afl_piso_modo = (u8)get_valuen(param, "fa2pmo=", 0, 3);
	else afl_piso_modo = (ant->piso_modo <= AFL_PISO_MODO_BOOST) ? ant->piso_modo : AFL_PISO_MODO_SB_C2;
	if(strstr(param, "fa2pi=")) afl_piso_c100 = afl_parse_param_c100(param, "fa2pi=", AFL_PISO_MIN_C100, AFL_PISO_MAX_C100, ant->piso_c100);
	else afl_piso_c100 = (ant->piso_c100 >= AFL_PISO_MIN_C100 && ant->piso_c100 <= AFL_PISO_MAX_C100) ? ant->piso_c100 : AFL_PISO_DEF_C100;
	afl_piso_c100 = ((afl_piso_c100 + 5U) / 10U) * 10U;
	if(afl_piso_c100 < AFL_PISO_MIN_C100) afl_piso_c100 = AFL_PISO_MIN_C100;
	if(afl_piso_c100 > AFL_PISO_MAX_C100) afl_piso_c100 = AFL_PISO_MAX_C100;
	afl_alvo_var = IS_MARKED("fa2av=1") ? 1 : 0;
	{
		const u16 max_ps2_c100 = (u16)webman_config->maxfan * 100U;
		u16 ps2_calc_c100 = afl_ps2_calc_c100();
		const u16 ps2_def_c100 = (dfan_engine_count() <= 0) ? AFL_PS2_MAN_DEF_C100 : ps2_calc_c100;
		u16 ps2_dig_c100  = strstr(param, "fsp0=")
			? afl_parse_param_c100(param, "fsp0=", AFL_PS2_MIN_C100, max_ps2_c100, (ant->ps2_c100 >= AFL_PS2_MIN_C100) ? ant->ps2_c100 : ps2_def_c100)
			: ((ant->ps2_c100 >= AFL_PS2_MIN_C100) ? ant->ps2_c100 : ps2_def_c100);
		u16 dig_1d = ((ps2_dig_c100 + 5U) / 10U) * 10U;
		u16 ant_1d = ((ant->ps2_c100 + 5U) / 10U) * 10U;
		const u8 tem_p2m = strstr(param, "fa2p2m=") ? 1 : 0;
		const u8 tem_pm  = strstr(param, "fa2pm=") ? 1 : 0;
		u8 modo_new = tem_p2m ? (u8)get_valuen(param, "fa2p2m=", 0, 2)
		            : (tem_pm ? (get_valuen(param, "fa2pm=", 0, 1) ? AFL_PS2_MODO_MANUAL : AFL_PS2_MODO_AUTO) : ant->ps2_modo);
		if(!tem_p2m && !tem_pm && dig_1d != ant_1d && modo_new == AFL_PS2_MODO_AUTO) modo_new = AFL_PS2_MODO_MANUAL;
		if((dfan_engine_count() <= 0 || IS_MARKED("temp=1")) && modo_new == AFL_PS2_MODO_AUTO) modo_new = AFL_PS2_MODO_MANUAL;
		afl_ps2_auto_ref_c100 = ps2_calc_c100;
		afl_ps2_sessao_c100   = ps2_calc_c100;
		afl_ps2_modo   = modo_new;
		afl_ps2_manual = (modo_new == AFL_PS2_MODO_MANUAL) ? 1 : 0;
		if(modo_new == AFL_PS2_MODO_AUTO) afl_ps2_c100 = ps2_calc_c100;
		else afl_ps2_c100 = dig_1d;
		webman_config->ps2_rate = (modo_new == AFL_PS2_MODO_SYSCON) ? 0 : (u8)((afl_ps2_c100 + 50U) / 100U);
	}
	if(strstr(param, "fa2m="))
	{
		char m_nm[16];
		afl_parse_token_str(param, "fa2m=", m_nm, (int)sizeof(m_nm));
		afl_engine_idx = (u8)dfan_engine_find_or_default(m_nm);
	}
	else
		afl_engine_idx = (u8)dfan_engine_sanitiza((int)ant->engine_idx);
	afl_p8_parse_query(param, (int)afl_engine_idx);
	afl_engine_sync_flags();
	const u8 is_manual = (IS_MARKED("&temp=1") || !strncmp(param, "temp=1", 6)) ? 1 : 0;
	if(webman_config->fanc && !is_manual && dfan_engine_tem_purge((int)afl_engine_idx))
	{
		afl_kiss_purge   = IS_MARKED("fa2pg=1") ? 1 : 0;
		afl_purge_jogo_s = strstr(param, "fa2pj=") ? afl_parse_param_u16(param, "fa2pj=", 0U, AFL_PURGE_MAX_S, ant->purge_jogo_s) : ant->purge_jogo_s;
		afl_purge_xmb_s  = strstr(param, "fa2px=") ? afl_parse_param_u16(param, "fa2px=", 0U, AFL_PURGE_MAX_S, ant->purge_xmb_s)  : ant->purge_xmb_s;
	}
	else
	{
		afl_kiss_purge   = ant->kiss_purge;
		afl_purge_jogo_s = ant->purge_jogo_s;
		afl_purge_xmb_s  = ant->purge_xmb_s;
	}
	const u8 salva_preset = (parcial && IS_MARKED("ppr=1")) ? 1 : 0;
	if(salva_preset && webman_config->fanc && !is_manual)
		afl_presets_upsert(afl_xmb_c100, afl_cell_c100, afl_rsx_c100, afl_tol_c100,
		                   afl_boost_max_c100, afl_ps2_manual ? afl_ps2_c100 : 0U, afl_ps2_manual,
		                   afl_purge_jogo_s, afl_purge_xmb_s, 1);
	afl_perfil_ui = afl_ui_perfil_detecta();
	{
		const u16 man_max_c100 = ((u16)webman_config->maxfan * 100U < AFL_MAN_MAX_C100) ? ((u16)webman_config->maxfan * 100U) : AFL_MAN_MAX_C100;
		u16 mn_raw = strstr(param, "manu=")
			? afl_parse_param_c100(param, "manu=", AFL_MAN_MIN_C100, man_max_c100, ant->man_c100)
			: ((ant->man_c100 >= AFL_MAN_MIN_C100 && ant->man_c100 <= man_max_c100) ? ant->man_c100 : 3500U);
		u16 mi_raw = strstr(param, "mt=")
			? afl_parse_param_c100(param, "mt=", 0U, AFL_MAN_IG_MAX_C100, ant->man_ig_c100)
			: ((ant->man_ig_c100 <= AFL_MAN_IG_MAX_C100) ? ant->man_ig_c100 : 0U);
		afl_man_c100    = ((mn_raw + 5U) / 10U) * 10U;
		afl_man_ig_c100 = ((mi_raw + 5U) / 10U) * 10U;
		if(afl_man_c100 < AFL_MAN_MIN_C100) afl_man_c100 = AFL_MAN_MIN_C100;
		if(afl_man_c100 > man_max_c100)     afl_man_c100 = man_max_c100;
		if(afl_man_ig_c100 > AFL_MAN_IG_MAX_C100) afl_man_ig_c100 = AFL_MAN_IG_MAX_C100;
		webman_config->man_rate   = (u8)((afl_man_c100    + 50U) / 100U);
		webman_config->man_ingame = (u8)((afl_man_ig_c100 + 50U) / 100U);
	}
	if(dfan_engine_count() <= 0 && webman_config->fanc && !is_manual) webman_config->fanc = DISABLED;
	webman_config->man_speed = is_manual ? afl_pct_c100_to_pwm(afl_man_c100) : FAN_AUTO;
	afl_af_modo = !webman_config->fanc ? 2U : (is_manual ? 1U : 3U);
	original_fanc = ENABLED;
	max_temp = 0;
	if(webman_config->fanc)
	{
		if(webman_config->man_speed == FAN_AUTO)
		{
			max_temp = webman_config->dyn_temp;
			afl_atualiza_max_eff_ui();
		}
		else
		{
			max_temp_eff = 0; max_temp_eff_c100 = 0; max_temp_rsx_eff_c100 = 0; max_temp_modo = 0;
			set_fan_speed(webman_config->man_speed);
		}
	}
	else
	{
		max_temp_eff = 0; max_temp_eff_c100 = 0; max_temp_rsx_eff_c100 = 0; max_temp_modo = 0;
		restore_fan(SYSCON_MODE);
	}
	webman_config->nowarn = 0;
	{
		/* Fase 2B: registra 100% das alteracoes de botoes/campos do painel no AUTOFAN_DIAG.txt */
		char df[96]; int dp = 0;
		df[0] = 0;
		const char m_old = !ant->fanc ? 'S' : ((ant->man_speed == FAN_AUTO) ? 'A' : 'M');
		const char m_new = !webman_config->fanc ? 'S' : ((webman_config->man_speed == FAN_AUTO) ? 'A' : 'M');
		if(m_old != m_new) dp += snprintf(df + dp, sizeof(df) - dp, "M:%c->%c ", m_old, m_new);
		if(ant->engine_idx != afl_engine_idx && dp < 78) dp += snprintf(df + dp, sizeof(df) - dp, "E:%s->%s ", dfan_engine_nome(ant->engine_idx), dfan_engine_nome(afl_engine_idx));
		if((ant->xmb_c100 != afl_xmb_c100 || ant->cell_c100 != afl_cell_c100 || ant->rsx_c100 != afl_rsx_c100 || ant->tol_c100 != afl_tol_c100) && dp < 66)
			dp += snprintf(df + dp, sizeof(df) - dp, "T:%u/%u/%u/%u ", (unsigned)afl_xmb_c100, (unsigned)afl_cell_c100, (unsigned)afl_rsx_c100, (unsigned)afl_tol_c100);
		if(ant->bm_c100 != afl_boost_max_c100 && dp < 78) dp += snprintf(df + dp, sizeof(df) - dp, "B:%u ", (unsigned)afl_boost_max_c100);
		if((ant->piso_modo != afl_piso_modo || ant->piso_c100 != afl_piso_c100) && dp < 72) dp += snprintf(df + dp, sizeof(df) - dp, "PI:m%u/%u ", (unsigned)afl_piso_modo, (unsigned)afl_piso_c100);
		if(ant->alvo_var != afl_alvo_var && dp < 82) dp += snprintf(df + dp, sizeof(df) - dp, "AV:%u ", (unsigned)afl_alvo_var);
		if((ant->ps2_modo != afl_ps2_modo || ant->ps2_c100 != afl_ps2_c100) && dp < 74) dp += snprintf(df + dp, sizeof(df) - dp, "P2:m%u/%u ", (unsigned)afl_ps2_modo, (unsigned)afl_ps2_c100);
		if((ant->man_c100 != afl_man_c100 || ant->man_ig_c100 != afl_man_ig_c100) && dp < 74) dp += snprintf(df + dp, sizeof(df) - dp, "MN:%u+%u ", (unsigned)afl_man_c100, (unsigned)afl_man_ig_c100);
		if((ant->kiss_purge != afl_kiss_purge || ant->purge_jogo_s != afl_purge_jogo_s || ant->purge_xmb_s != afl_purge_xmb_s) && dp < 70)
			dp += snprintf(df + dp, sizeof(df) - dp, "PG:%u(%u/%u) ", (unsigned)afl_kiss_purge, (unsigned)afl_purge_jogo_s, (unsigned)afl_purge_xmb_s);
		if(ant->gravar_logs != afl_gravar_logs && dp < 82) dp += snprintf(df + dp, sizeof(df) - dp, "LG:%u ", (unsigned)afl_gravar_logs);
		if(ant->fa2_clkj != webman_config->fa2_clkj && dp < 82) dp += snprintf(df + dp, sizeof(df) - dp, "CK:%u ", (unsigned)webman_config->fa2_clkj);
#ifdef OVERCLOCKING
		if((ant->gc != webman_config->gpu_core || ant->gv != webman_config->gpu_vram || ant->g1 != webman_config->gpu2_core || ant->g2 != webman_config->gpu2_vram) && dp < 74)
			dp += snprintf(df + dp, sizeof(df) - dp, "OC:%u/%u-%u/%u ", 50U*webman_config->gpu_core, 25U*webman_config->gpu_vram, 50U*webman_config->gpu2_core, 25U*webman_config->gpu2_vram);
#endif
		if(dp == 0) strcopy(df, "sem_alteracao");
		afl_pat_gd.autoriza_ticks = 2;
		afl_diag_ev(m_new, (m_new == 'A' && dfan_engine_count() > 0) ? dfan_engine_nome((int)afl_engine_idx) : "BASE", salva_preset ? "UI_PRESET_SV" : "UI_SAVE", df, 2);
	}
	if(parcial)
	{
#ifdef BDVD_REGION
		cobra_read_config(cobra_config);
		if(webman_config->fanc)
			cobra_config->fan_speed = (webman_config->man_speed < MIN_FANSPEED_8BIT) ? 1 : webman_config->man_speed;
		else
			cobra_config->fan_speed = 0;
		cobra_write_config(cobra_config);
#endif
		afl_alvos_grava();
		save_file(WM_CONFIG_FILE, (char*)wmconfig, sizeof(WebmanCfg));
		afl_cfg_mudou = 1;
	}
}


static void setup_parse_settings(char *param)
{
	/* Acao parcial do painel AutoFan em /setup.ps3: excluir preset (?pdl=N) */
	if(islike(param, "pdl="))
	{
		afl_salvando = 1;
		if(!afl_presets_ok) afl_presets_carrega(0);
		const int idx  = (int)get_valuen(param, "pdl=", 0, AFL_MAX_PRESETS - 1);
		char del_nm[16]; del_nm[0] = 0;
		if(idx >= 0 && idx < (int)afl_presets_n) strcopy(del_nm, afl_presets[idx].nome);
		const int nidx = afl_presets_excluir(idx, 1);
		if(nidx >= 0 && nidx < (int)afl_presets_n)
		{
			char dd[48]; snprintf(dd, sizeof(dd), "del=%s -> ativo=%s", del_nm[0] ? del_nm : "?", afl_presets[nidx].nome);
			afl_diag_ev('A', dfan_engine_count() > 0 ? dfan_engine_nome((int)afl_engine_idx) : "BASE", "UI_PRESET_DL", dd, 2);
			const afl_preset_t *pr = &afl_presets[nidx];
			afl_xmb_c100       = pr->xmb_c100;
			afl_cell_c100      = pr->cell_c100;
			afl_rsx_c100       = pr->rsx_c100;
			afl_tol_c100       = pr->tol_c100;
			afl_boost_max_c100 = pr->boost_c100;
			afl_purge_jogo_s   = pr->purge_jogo_s;
			afl_purge_xmb_s    = pr->purge_xmb_s;
			afl_trava_alvo_xmb();
			u16 ps2_calc_c100 = afl_ps2_calc_c100();
			afl_ps2_auto_ref_c100 = ps2_calc_c100;
			afl_ps2_sessao_c100   = ps2_calc_c100;
			if(afl_ps2_modo != AFL_PS2_MODO_SYSCON)
			{
				if(pr->ps2_manual && pr->ps2_c100 >= AFL_PS2_MIN_C100) { afl_ps2_modo = AFL_PS2_MODO_MANUAL; afl_ps2_manual = 1; afl_ps2_c100 = pr->ps2_c100; }
				else { afl_ps2_modo = (dfan_engine_count() > 0) ? AFL_PS2_MODO_AUTO : AFL_PS2_MODO_MANUAL; afl_ps2_manual = (afl_ps2_modo == AFL_PS2_MODO_MANUAL) ? 1 : 0; afl_ps2_c100 = ps2_calc_c100; }
				webman_config->ps2_rate = (u8)((afl_ps2_c100 + 50U) / 100U);
			}
			if(webman_config->fanc && webman_config->man_speed == FAN_AUTO)
			{
				max_temp = webman_config->dyn_temp;
				afl_atualiza_max_eff_ui();
			}
			afl_alvos_grava();
			save_file(WM_CONFIG_FILE, (char*)wmconfig, sizeof(WebmanCfg));
			afl_cfg_mudou = 1;
		}
		afl_salvando = 0;
		return;
	}
	/* Acao parcial do painel AutoFan em /setup.ps3: botao Salvar / Alterar / Criar do painel (?afsv=1&...) */
	if(islike(param, "afsv=1") && !strstr(param, "wm_sv=1") && !strstr(param, "&ic="))
	{
		afl_ant_cfg_t ant;
		afl_salvando = 1;
		if(!afl_presets_ok) afl_presets_carrega(0);
		afl_setup_captura_ant(&ant);
		afl_setup_aplica_painel(param, 1, &ant);
		afl_salvando = 0;
		return;
	}
	if(!strstr(param, "wm_sv=1") && !strstr(param, "&ic=") && !islike(param, "ic="))
		return;

	afl_ant_cfg_t ant;
	afl_salvando = 1;
	if(!afl_presets_ok) afl_presets_carrega(0);
	afl_setup_captura_ant(&ant);
	_memset(webman_config, sizeof(WebmanCfg) - 12); // reset wm_config except resource_id[10]
	webman_config->version   = 0x1337;
	webman_config->fa2_lite  = AFL_MARCA;
	webman_config->fa2_owner = AFL_CFG_OWNER_AF;

	get_param("&autop=", webman_config->autoboot_path, param, 255);

	if((webman_config->autoboot_path[0] != '/') && !islike(webman_config->autoboot_path, "http")) strcopy(webman_config->autoboot_path, DEFAULT_AUTOBOOT_PATH);

	webman_config->usb0 = IS_MARKED("u0=1");
	webman_config->usb1 = IS_MARKED("u1=1");
	webman_config->usb2 = IS_MARKED("u2=1");
	webman_config->usb3 = IS_MARKED("u3=1");
	webman_config->usb6 = IS_MARKED("u6=1");
	webman_config->usb7 = IS_MARKED("u7=1");

	webman_config->dev_sd = IS_MARKED("x0=1");
	webman_config->dev_ms = IS_MARKED("x1=1");
	webman_config->dev_cf = IS_MARKED("x2=1");
	webman_config->npdrm  = IS_MARKED("np=1");

#ifdef USE_NTFS
	webman_config->ntfs = IS_MARKED("xn=1");
#endif

	webman_config->lastp = IS_MARKED("lp=1");
	webman_config->autob = IS_MARKED("ab=1");
	webman_config->delay = IS_MARKED("dy=1");

#ifdef COBRA_ONLY
	webman_config->nosnd0 = IS_MARKED("sn=1");
#endif

	webman_config->nobeep = IS_UNMARKED("nb=1");
	webman_config->wm_proxy = IS_UNMARKED("wp=1");
	webman_config->msg_icon = IS_UNMARKED("mn=1");
#ifdef PLAY_MUSIC
	webman_config->music = get_valuen(param, "&ms=", 0, 3);
#endif
#ifdef PKG_HANDLER
	webman_config->auto_install_pkg = IS_UNMARKED("ai=1");
#endif
#ifdef UNLOCK_SAVEDATA
	webman_config->unlock_savedata = IS_MARKED("up=1");
#endif
#ifdef ARTEMIS_PRX
	webman_config->artemis = IS_MARKED("ar=1");
#endif
#ifdef PS3MON_SPRX
	webman_config->ps3mon = IS_MARKED("pm=1");
	if(webman_config->ps3mon)
		load_vsh_plugin(PS3MON_SPRX);
	else
		unload_vsh_plugin(PS3MON_SPRX);
#endif

	// show qr code
	webman_config->qr_code = IS_MARKED("qr=1");
	
#ifdef FIX_CLOCK
	// auto fix clock
	webman_config->auto_fixclock = IS_MARKED("ac=1");
#endif
/* OVERCLOCKING e Clock por jogo aplicados unificadamente em afl_setup_aplica_painel() */

	//Wait for any USB device to be ready
	webman_config->bootd = get_valuen(param, "&b=", 0, 30);

	//Wait additionally for each selected USB device to be ready
	webman_config->boots = get_valuen(param, "&s=", 0, 30);

	webman_config->blind = IS_MARKED("bl=1");
	if(webman_config->blind)
		enable_dev_blind(NO_MSG);
	else
		disable_dev_blind();

#ifdef NOBD_PATCH
	webman_config->noBD = IS_MARKED("bd=1"); apply_noBD_patches(webman_config->noBD, false);
#endif

	webman_config->root    = IS_UNMARKED("rt=1");
	webman_config->nosetup = IS_MARKED("ns=1");
	webman_config->nogrp   = IS_MARKED("ng=1");
	webman_config->sman    = IS_MARKED("sm=1");
	webman_config->prodg   = IS_MARKED("pg=1");

#ifdef NOSINGSTAR
	webman_config->noss = IS_MARKED("nss=1");
	no_singstar_icon();
#endif
#ifndef LITE_EDITION
	webman_config->chart = IS_MARKED("ct=1");
#endif
#ifdef COBRA_ONLY
	webman_config->cmask = 0;
	if(IS_UNMARKED("ps1=1")) webman_config->cmask|=PS1;
	if(IS_UNMARKED("psp=1")) webman_config->cmask|=PSP;
	if(IS_UNMARKED("blu=1")) webman_config->cmask|=BLU;
	if(IS_UNMARKED("dvd=1")) webman_config->cmask|=DVD;
#else
	webman_config->cmask=(PSP | PS1 | BLU | DVD);
#endif
	if(IS_UNMARKED("ps3=1")) webman_config->cmask|=PS3;
	if(IS_UNMARKED("ps2=1")) webman_config->cmask|=PS2;

	webman_config->pspl   = IS_MARKED("psl=1");
	webman_config->ps2l   = IS_MARKED("p2l=1");
	webman_config->rxvid  = IS_MARKED("rxv=1");
	webman_config->ps1emu = IS_MARKED("pse=1");
	webman_config->ps2emu = IS_MARKED("b2n=1");

	webman_config->ps1rom = IS_MARKED("psr=1"); // 0=ps1_rom.bin, 1=ps1_bios.bin

	webman_config->app_home = IS_UNMARKED("ap=1"); // Mount JB GAMES as /app_home
#ifdef MOUNT_GAMEI
	webman_config->gamei = IS_MARKED("gmi=1");
#endif
#ifdef MOUNT_ROMS
	webman_config->roms  = IS_MARKED("rom=1");
#endif

	webman_config->ignore = IS_MARKED("igf=1"); // ignore game in content scanning

	webman_config->combo = webman_config->combo2 = 0;

#ifdef SYS_ADMIN_MODE
	if(IS_MARKED("adm=1")) {webman_config->combo|=SYS_ADMIN, sys_admin = 0;} else sys_admin = 1;
#endif

	if(IS_UNMARKED("pfs=1")) webman_config->combo|=FAIL_SAFE;
	if(IS_UNMARKED("pss=1")) webman_config->combo|=SHOW_TEMP;
	if(IS_UNMARKED("ppv=1")) webman_config->combo|=PREV_GAME;
	if(IS_UNMARKED("pnx=1")) webman_config->combo|=NEXT_GAME;
	if(IS_UNMARKED("psd=1")) webman_config->combo|=SHUT_DOWN;
	if(IS_UNMARKED("pid=1")) webman_config->combo|=SHOW_IDPS;
	if(IS_UNMARKED("prs=1")) webman_config->combo|=RESTARTPS;
	if(IS_UNMARKED("puw=1")) webman_config->combo|=UNLOAD_WM;
	if(IS_UNMARKED("pf1=1")) webman_config->combo|=MANUALFAN;
	if(IS_UNMARKED("pf2=1")) webman_config->combo|=MINDYNFAN;
	if(IS_UNMARKED("pdf=1")) webman_config->combo|=DISABLEFC;
	if(IS_UNMARKED("psc=1")) webman_config->combo|=DISABLESH;
	if(IS_UNMARKED("hom=1")) webman_config->combo|=GOTO_HOME;
#ifdef WM_REQUEST
	if(IS_UNMARKED("fps=1")) webman_config->combo|=C_FPSINFO;
#endif
	if(IS_UNMARKED("kcc=1")) webman_config->keep_ccapi = true;

#ifdef COBRA_NON_LITE
	if(IS_UNMARKED("pdc=1")) webman_config->combo|=DISACOBRA;
	if(IS_UNMARKED("cf2=1")) webman_config->ps2config = true;
#endif

#ifdef COBRA_ONLY
	webman_config->sc8mode = IS_MARKED("sc8=1") ? PS3MAPI_ENABLED : PS3MAPI_DISABLED;

	webman_config->bus = IS_MARKED("bus=1");
	webman_config->deliso = IS_MARKED("dx=1"); if(!webman_config->deliso) cellFsUnlink(DEL_CACHED_ISO);
#endif
	webman_config->autoplay = IS_MARKED("apd=1");
#ifdef REX_ONLY
	if(IS_UNMARKED("pr0=1")) webman_config->combo2|=REBUGMODE;
	if(IS_UNMARKED("pr1=1")) webman_config->combo2|=NORMAMODE;
	if(IS_UNMARKED("pr2=1")) webman_config->combo2|=DEBUGMENU;

	if(IS_UNMARKED("p2c=1")) webman_config->combo2|=PS2TOGGLE;
#endif

#ifdef PKG_HANDLER
	if(IS_UNMARKED("pkg=1")) webman_config->combo2|=INSTALPKG;
#endif
	if(IS_UNMARKED("pgd=1")) webman_config->combo2|=EXTGAMDAT;
#ifndef LITE_EDITION
	if(IS_UNMARKED("p2s=1")) webman_config->combo2|=PS2SWITCH;
#endif
#ifdef NET_SUPPORT
	if(IS_UNMARKED("pn0=1")) webman_config->combo2|=MOUNTNET0;
	if(IS_UNMARKED("pn1=1")) webman_config->combo2|=MOUNTNET1;
#endif
	if(IS_UNMARKED("psv=1")) webman_config->combo2|=CUSTOMCMB;
	if(IS_UNMARKED("pxr=1")) webman_config->combo2|=XMLREFRSH;
	if(IS_UNMARKED("umt=1")) webman_config->combo2|=UMNT_GAME;
	if(IS_UNMARKED("pld=1")) webman_config->combo2|=PLAY_DISC;

#ifdef COBRA_ONLY
	if(IS_UNMARKED("vs=1")) webman_config->combo2|=C_VSHMENU;
	if(IS_UNMARKED("gm=1")) webman_config->combo2|=C_SLAUNCH;
#endif

#ifdef VIDEO_REC
	if(IS_UNMARKED("vrc=1")) webman_config->combo2|=VIDRECORD;
#endif

	webman_config->info  = get_valuen(param, "&xi=", 0, 0x33); // XMB info level
	webman_config->minfo = get_valuen(param, "&mi=", 0, 3);    // Mount info level

	webman_config->wmstart = IS_MARKED("wn=1");
	webman_config->tid     = IS_MARKED("tid=1");
	webman_config->poll    = IS_MARKED("pl=1" );
	webman_config->use_filename = IS_UNMARKED("sfo=1"); // show filename instead of title in PARAM.SFO
#ifdef AUTO_POWER_OFF
	if(IS_UNMARKED("pw=1" )){setAutoPowerOff(false); AutoPowerOffGame = AutoPowerOffVideo = -1; webman_config->auto_power_off = 1;}
#endif
	webman_config->ftpd = IS_MARKED("ft=1" );
//	webman_config->nopad = IS_MARKED("xp=1");

//	if( IS_MARKED("ic=0" )) webman_config->nocov = SHOW_MMCOVERS;	 // default
	if( IS_MARKED("nc=1" )) webman_config->nocov = SHOW_ICON0;	else // (0 = Use MM covers, 1 = Use ICON0.PNG, 2 = No game icons, 3 = Online Covers)
	if( IS_MARKED("ic=1" )) webman_config->nocov = SHOW_ICON0;	else
	if( IS_MARKED("ic=2" )) webman_config->nocov = SHOW_DISC;	else
	if( IS_MARKED("ic=3" )) webman_config->nocov = ONLINE_COVERS;

	webman_config->ftp_port = get_port(param, "ff=", 21);
	webman_config->ftp_timeout = get_valuen(param, "tm=", 0, 255); //mins

#ifdef PS3NET_SERVER
	webman_config->netsrvd = IS_MARKED("nd=1");
	webman_config->netsrvp = get_port(param, "netp=", NETPORT);
#endif

#ifdef FIX_GAME
	webman_config->fixgame = get_valuen(param, "fm=", 0, 2);
	if(IS_MARKED("nf=1")) webman_config->fixgame = FIX_GAME_DISABLED;
#endif

#ifdef COBRA_ONLY
	webman_config->nospoof = IS_MARKED("nsp=1"); //don't spoof fw version
	if(c_firmware >= 4.53f) webman_config->nospoof = 1;
#endif

	webman_config->bind = IS_MARKED("bn=1");

	get_param("pwd=", webman_config->ftp_password, param, 20);

	webman_config->refr = IS_MARKED("rf=1");

#ifdef LAUNCHPAD
	webman_config->launchpad_xml = IS_UNMARKED("lx=1");
	webman_config->launchpad_grp = IS_MARKED("lg=1");
#endif

#ifndef LITE_EDITION
	webman_config->reloadxmb = get_valuen(param, "rx=", 0, 2);
#endif

	/* Aplica painel unico Dtools AutoFan + Engine Setup P8 + clocks */
	afl_setup_aplica_painel(param, 0, &ant);

	webman_config->foot=get_valuen(param, "fp=", 0, 8); set_buffer_sizes(webman_config->foot);
	webman_config->vsh_mc = get_valuen(param, "mc=", 0, 4);

#ifdef REMOVE_SYSCALLS
	webman_config->dsc = IS_MARKED("dsc=1");
#endif

	webman_config->spp = 0;
#ifdef COBRA_ONLY
	#ifdef REMOVE_SYSCALLS
	if(IS_MARKED("spp=1"))  webman_config->spp|=1;  //remove syscalls & history
	#endif
	if(IS_MARKED("shh=1"))  webman_config->spp|=2;  //remove history & block psn servers (offline mode)
	#ifdef OFFLINE_INGAME
	if(IS_MARKED("shh=2"))  webman_config->spp|=4;  //offline mode in game
	#endif
#endif
#ifdef SPOOF_CONSOLEID
	if(IS_MARKED("id1=1"))  webman_config->sidps = 1; //spoof IDPS
	if(IS_MARKED("id2=1"))  webman_config->spsid = 1; //spoof PSID

	get_param("vID1=", webman_config->vIDPS1, param, 16);
	get_param("vID2=", webman_config->vIDPS2, param, 16);

	get_param("vPS1=", webman_config->vPSID1, param, 16);
	get_param("vPS2=", webman_config->vPSID2, param, 16);

	spoof_idps_psid();
#endif

#ifdef VIDEO_REC
	char value[8];

	// set video format
	if(get_param("vif=", value, param, 4))
	{
		rec_video_format = webman_config->rec_video_format = convertH(value);
	}
	// set audio format
	if(get_param("auf=", value, param, 4))
	{
		rec_audio_format = webman_config->rec_audio_format = convertH(value);
	}
#endif

	profile = webman_config->profile = get_valuen(param, "&usr=", 0, 5);
	webman_config->lang = 0; //English

#ifndef ENGLISH_ONLY
	webman_config->lang = get_valuen(param, "&l=", 0, LANG_CUSTOM);
	if(webman_config->lang > 22) webman_config->lang = LANG_CUSTOM; // Custom LANG_XX.TXT

	update_language();
#endif

#ifdef COBRA_ONLY
 #ifdef NET_SUPPORT
	char field[8];
	for(u8 id = 0; id < netsrvs; id++)
	{
		webman_config->neth[id][0] = NULL, webman_config->netp[id] = NETPORT;

		sprintf(field, "nd%i=", id);
		if(IS_MARKED(field))  webman_config->netd[id] = 1;

		sprintf(field, "neth%i=", id);
		if(get_param(field, webman_config->neth[id], param, 16))
		{
			sprintf(field, "netp%i=", id);
			webman_config->netp[id] = get_port(param, field, NETPORT);
		}
	}

	get_param("aip=", webman_config->allow_ip, param, 16);
	webman_config->nsd = IS_UNMARKED("nsd=1");
 #endif
#endif

#ifndef LITE_EDITION
	#ifdef USE_UACCOUNT
	get_param("uacc=", webman_config->uaccount, param, 8);
	#endif

	webman_config->homeb = IS_MARKED("hm=");

	get_param("hurl=", webman_config->home_url, param, 255);
#endif

#ifdef BDVD_REGION
	cobra_read_config(cobra_config);

	cobra_config->bd_video_region  = get_valuen(param, "bdr=", 0, 4);  //BD Region
	cobra_config->dvd_video_region = get_valuen(param, "dvr=", 0, 32); //DVD Region

	if(webman_config->fanc)
		cobra_config->fan_speed = (webman_config->man_speed < MIN_FANSPEED_8BIT) ? 1 : webman_config->man_speed;
	else
		cobra_config->fan_speed = 0; // SYSCON

	cobra_write_config(cobra_config);
#endif

#if defined(WM_CUSTOM_COMBO) || defined(WM_REQUEST)
	char command[256];

	size_t cmdlen = get_param("ccbo=", command, param, 255);

 #ifdef WM_CUSTOM_COMBO
	if(save_file(WM_CUSTOM_COMBO "r2_square", command, cmdlen) != CELL_FS_SUCCEEDED)
 #endif
	save_file(WM_COMBO_PATH, command, cmdlen);
#endif
	afl_cfg_mudou = 1;
	afl_salvando  = 0;
}

static void afl_setup_emite_painel(char *buffer, char *html)
{
	//fan control settings (ps3-DTOOLS Lite v5.6 - interface unica em /setup.ps3)
	concat(buffer,
		"<style>"
		"#fpan{max-width:740px;}"
		"#ftit{width:100%;table-layout:fixed;border-collapse:collapse;margin:4px 0 10px 0;}"
		"#ftit td{padding:0;vertical-align:top;white-space:nowrap;}"
		"#ftit td.ftl{width:29%;}#ftit td.ftc{width:42%;text-align:center;font-weight:bold;letter-spacing:0.3px;}"
		"#ftit td.ftr{width:29%;text-align:right;font-weight:bold;letter-spacing:0.3px;}"
		"#ftit .fsub{font-size:88%;font-weight:normal;opacity:0.9;letter-spacing:0.2px;}"
		"#fman{width:100%;border-collapse:collapse;margin:0;}#fman td{padding:0;vertical-align:middle;white-space:nowrap;}#fman td.femg{text-align:right;font-family:monospace;}"
		"#fctx{margin:8px 0 8px 0;border-collapse:collapse;}#fctx td{padding:1px 0;white-space:nowrap;vertical-align:top;}"
		"#fctx td.fl{width:84px;}#fctx td.fhw{font-family:monospace;font-weight:bold;padding-right:6px;}#fctx td.fsp{font-family:monospace;padding:1px 8px;opacity:0.75;}"
		"#fauto.adim #fctx,#fauto.adim .finl,#fauto.adim #ftbl,#fauto.adim .fpa,#fboost.dim,#fpgw.dim,#favw.dim,.rdim{opacity:0.40;}"
		".fprow{width:100%;margin:4px 0 8px 0;border-collapse:collapse;}.fprow td{padding:2px 0;vertical-align:middle;white-space:nowrap;}"
		".fprow td.fl{width:84px;}"
		"#fa2p{min-width:112px;cursor:pointer;}"
		".fpb{margin-left:6px;padding:1px 8px;cursor:pointer;font-size:90%;}.fpb:disabled{opacity:0.45;cursor:default;}"
		"#fchk{margin:2px 0 0 0;border-collapse:collapse;}#fchk td{padding:0;vertical-align:middle;white-space:nowrap;}#fchk td.fpg{padding-left:48px;}"
		".finl{width:100%;margin:4px 0;border-collapse:collapse;}.finl td{padding:2px 0;vertical-align:middle;white-space:nowrap;}"
		".finl td.fl{width:84px;}.finl td.fv{padding-right:8px;}"
		".finl input[type=text],#ftbl input[type=text]{width:56px;text-align:center;font-family:monospace;}"
		"#ftbl{margin:8px 0 10px 0;border-collapse:collapse;}#ftbl td,#ctbl td{white-space:nowrap;padding:3px 0;}"
		"#ftbl td.fl{width:84px;}#ftbl td.fv{padding-right:16px;}"
		"#ctbl{margin-top:8px;}#ctbl td.fr{text-align:right;padding-right:6px;}#ctbl td.fg{padding-right:24px;}"
		"#fpan .fsig{text-align:center;margin:12px 0 4px 0;font-size:90%;opacity:0.9;}#fp8w{margin:0;}#fp8{max-height:0px;overflow:hidden;}.fp8h{display:flex;justify-content:space-between;align-items:center;margin:6px 0;font-weight:bold;max-width:740px;}.fp8r{margin:4px 0;white-space:nowrap;overflow-x:auto;max-width:740px;}.fp8r select,.fp8r input[type=text]{font-family:monospace;}.fp8m label,.fp8l label{margin-right:10px;cursor:pointer;}.fp8m .fp8sep{margin:0 6px;opacity:0.5;}.fp8g{width:100%;max-width:740px;border-collapse:collapse;margin:6px 0 8px 0;}.fp8g td{padding:3px 6px 3px 0;vertical-align:middle;white-space:nowrap;}.fp8g td.p8l{width:13%;}.fp8g td.p8v{width:16%;padding-right:10px;}.fp8g td.p8s{width:21%;padding-right:14px;}.fp8g input[type=text]{width:54px;text-align:center;font-family:monospace;}.fp8g input[type=range]{width:100%;margin:0;cursor:pointer;accent-color:#0088dd;}.p8dim{opacity:0.38;}"
		"</style>"
		"<div id=\"fpan\">" AFL_UI_TITULO);

	const u8 af_m_ui = !webman_config->fanc ? 2U : ((webman_config->man_speed == FAN_AUTO) ? 3U : 1U);
	concat(buffer, "<table id=\"fman\"><tr><td>");
	add_radio_button("temp", 1, "t_1", "Manual", " : ", (af_m_ui == 1U), buffer);
	{
		char mn_s[12], mi_s[12], em_tag[48];
		const char *tf = !afl_emerg_teste ? "" : (!afl_emerg_atuar ? (afl_emerg_desl_en ? " [TEST NOFAN SHD]" : " [TEST NOFAN NOSHD]") : (afl_emerg_desl_en ? " [TEST SHD]" : " [TEST]"));
		afl_fmt_c10(mn_s, (afl_man_c100 >= AFL_MAN_MIN_C100 && afl_man_c100 <= AFL_MAN_MAX_C100) ? afl_man_c100 : (u16)webman_config->man_rate * 100U);
		afl_fmt_c10(mi_s, (afl_man_ig_c100 <= AFL_MAN_IG_MAX_C100) ? afl_man_ig_c100 : (u16)webman_config->man_ingame * 100U);
		snprintf(em_tag, sizeof(em_tag), "EMG: %s %u/%u%s",
			dfan_emerg_nome((int)afl_emerg_idx),
			(unsigned)((afl_emerg_temp_c100 + 50U) / 100U),
			(unsigned)((afl_emerg_desl_c100 + 50U) / 100U), tf);
		sprintf(html, "<input name=\"manu\" type=\"number\" value=\"%s\" min=\"%u.0\" max=\"95.0\" step=\"0.1\" style=\"width:58px;text-align:center;\"> %% + "
		              "<input name=\"mt\" type=\"number\" value=\"%s\" min=\"0.0\" max=\"50.0\" step=\"0.1\" style=\"width:54px;text-align:center;\"> %% in-game"
		              "</td><td class=\"femg\">%s</td></tr></table>",
		              mn_s, (unsigned)MIN_FANSPEED, mi_s, em_tag);
		concat(buffer, html);
	}
	add_radio_button("temp", 2, "t_2", "SYSCON", "<br>", (af_m_ui == 2U), buffer);
	afl_engine_sync_flags();
	if(dfan_engine_count() <= 0)
	{
		concat(buffer, "<label style=\"opacity:0.5;\"><input type=\"radio\" name=\"temp\" id=\"t_3\" value=\"3\" disabled> AutoFan</label> : Engine "
		               "<select id=\"fa2m\" name=\"fa2m\" autocomplete=\"off\" style=\"min-width:96px;\" disabled>");
	}
	else
	{
		add_radio_button("temp", 3, "t_3", "AutoFan", " : Engine ", (af_m_ui == 3U), buffer);
		concat(buffer, "<select id=\"fa2m\" name=\"fa2m\" autocomplete=\"off\" style=\"min-width:96px;cursor:pointer;\" onchange=\"dm()\">");
	}
	if(dfan_engine_count() <= 0)
		concat(buffer, "<option value=\"NONE\" selected>(no engines)</option>");
	else
	{
		int eng_n = dfan_engine_count();
		int eng_ord[64];
		if(eng_n > 64) eng_n = 64;
		for(int ei = 0; ei < eng_n; ei++) eng_ord[ei] = ei;
		for(int i = 0; i < eng_n - 1; i++)
			for(int j = i + 1; j < eng_n; j++)
				if(dfan_str_cmp_ci(dfan_engine_nome(eng_ord[i]), dfan_engine_nome(eng_ord[j])) > 0)
				{ int t_i = eng_ord[i]; eng_ord[i] = eng_ord[j]; eng_ord[j] = t_i; }
		for(int ei = 0; ei < eng_n; ei++)
		{
			int mi = eng_ord[ei];
			sprintf(html, "<option value=\"%s\"%s>%s</option>", dfan_engine_nome(mi), (mi == (int)afl_engine_idx) ? " selected" : "", dfan_engine_nome(mi));
			concat(buffer, html);
		}
	}
	concat(buffer, "</select> <button type=\"button\" id=\"fa_sv\" class=\"fpb\" onclick=\"dfSaveCfg()\" title=\"Save active configuration without changing presets\">Save</button><br>");

	int pa_ui = 72, kp100 = 105, fl100 = 100, cnm_ui = 90, rnm_ui = 90, gclk_ui = 500, dsb_ui = 0, kx2_ui = 1092;
	u16 ps2_calc_ui = 2780;
	{
		char ac_s[12], ar_s[12], ax_s[12], tl_s[12], bm_s[12], p2_s[12], p2c_s[12];
		afl_presets_carrega(0);
		ps2_calc_ui = afl_ps2_calc_c100();
		dsb_ui = afl_ps2_dt_sb_c100();
		kx2_ui = afl_ps2_kxmb_int(NULL);
		const u16 ps2_val_ui = (afl_ps2_manual && afl_ps2_c100 >= AFL_PS2_MIN_C100) ? afl_ps2_c100 : ps2_calc_ui;
		pa_ui   = afl_ui_p_anc();
		cnm_ui  = afl_ui_nm_int(afl_cell_nm, 90);
		rnm_ui  = (afl_rsx_nm_num > 0) ? (int)afl_rsx_nm_num : afl_ui_nm_int(afl_rsx_nm,  90);
		gclk_ui = afl_ui_gpu_jogo_mhz();
		const u8 is_auto_ui = (af_m_ui == 3U) ? 1 : 0;

		afl_ui_ps2_fatores_int(&kp100, &fl100);
		afl_perfil_ui = afl_ui_perfil_detecta();
		if(afl_perfil_ui < 1 || afl_perfil_ui > afl_presets_n) afl_perfil_ui = (u8)(afl_presets_padrao_idx() + 1);

		afl_fmt_c100(ac_s, afl_cell_c100); afl_fmt_c100(ar_s, afl_rsx_c100);
		afl_fmt_c100(ax_s, afl_xmb_c100);  afl_fmt_c100(tl_s, afl_tol_c100);
		char pi_s[12];
		afl_fmt_c10 (bm_s, afl_boost_max_c100);
		afl_fmt_c10 (pi_s, (afl_piso_c100 >= AFL_PISO_MIN_C100 && afl_piso_c100 <= AFL_PISO_MAX_C100) ? afl_piso_c100 : AFL_PISO_DEF_C100);
		afl_fmt_c10 (p2_s, ps2_val_ui);
		afl_fmt_c10 (p2c_s, ps2_calc_ui);

		/* Hardware em 2 linhas alinhadas por colunas: CECHA00 - COK14 - CEL90 - RSX90/B03 / MULLION - CXR713 - SYS201 - K1 */
		{
			char hw_c3[12], hw_c4[20], sc_p[4][14];
			int sc_n = 0, si_c = 0;
			snprintf(hw_c3, sizeof(hw_c3), "CEL%s", afl_cell_nm);
			if(afl_rsx_rev[0]) snprintf(hw_c4, sizeof(hw_c4), "RSX%s/%s", afl_rsx_nm, afl_rsx_rev);
			else               snprintf(hw_c4, sizeof(hw_c4), "RSX%s", afl_rsx_nm);
			for(int k = 0; k < 4; k++) sc_p[k][0] = 0;
			if(afl_syscon_linha[0])
			{
				const char *q = afl_syscon_linha;
				sc_n = 1;
				while(*q && sc_n <= 4)
				{
					if(*q == '/') { if(sc_n < 4) { sc_n++; si_c = 0; } }
					else if(si_c < 13) { sc_p[sc_n - 1][si_c++] = *q; sc_p[sc_n - 1][si_c] = 0; }
					q++;
				}
			}
			sprintf(html, "<div id=\"fauto\"%s><table id=\"fctx\">"
				"<tr><td class=\"fl\">Hardware :</td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td></tr>",
				is_auto_ui ? "" : " class=\"adim\"",
				afl_hw_mod, afl_hw_pl, hw_c3, hw_c4);
			concat(buffer, html);
			if(sc_n >= 4)
			{
				sprintf(html, "<tr><td></td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\">%s</td></tr>",
					sc_p[0], sc_p[1], sc_p[2], sc_p[3]);
				concat(buffer, html);
			}
			else if(sc_n >= 2)
			{
				sprintf(html, "<tr><td></td><td class=\"fhw\">%s</td><td class=\"fsp\">-</td><td class=\"fhw\" colspan=\"5\">%s</td></tr>",
					sc_p[0], sc_p[1]);
				concat(buffer, html);
			}
			sprintf(html, "</table><input type=\"hidden\" id=\"fa2pm\" name=\"fa2pm\" autocomplete=\"off\" value=\"%u\">",
				(unsigned)(afl_ps2_manual ? 1 : 0));
			concat(buffer, html);
		}

		concat(buffer, "<table class=\"fprow\"><tr><td class=\"fl fpa\">Preset :</td>"
			"<td><select id=\"fa2p\" class=\"fpa\" name=\"fa2p\" autocomplete=\"off\" onchange=\"dfSel(this.value)\">");
		for(u8 pi = 0; pi < afl_presets_n; pi++)
		{
			sprintf(html, "<option value=\"%u\"%s>%s</option>",
				(unsigned)pi, ((u8)(pi + 1) == afl_perfil_ui) ? " selected" : "", afl_presets[pi].nome);
			concat(buffer, html);
		}
		sprintf(html, "</select>"
			"<button type=\"button\" id=\"fp_sv\" class=\"fpb\" onclick=\"dfSaveP()\" disabled>Update</button>"
			"<button type=\"button\" id=\"fp_dl\" class=\"fpb fpa\" onclick=\"dfDelP()\"%s>Delete</button>"
			"</td></tr></table>",
			(!is_auto_ui || afl_presets_n <= 1) ? " disabled" : "");
		concat(buffer, html);

		sprintf(html,
			"<table id=\"ftbl\"><tr><td class=\"fl\">Cell BE :</td>"
			"<td class=\"fv\"><input id=\"fc\" name=\"step\" accesskey=\"T\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"6\" size=\"5\" onchange=\"dfM(1)\"> &deg;C</td>"
			"<td class=\"fv\">RSX : <input id=\"fr\" name=\"fa2x\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"6\" size=\"5\" onchange=\"dfM(2)\"> &deg;C</td>",
			ac_s, ar_s);
		concat(buffer, html);

		sprintf(html,
			"<td>Tolerance : <input id=\"ft\" name=\"fa2y\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"5\" size=\"5\" onchange=\"dfM(3)\"> &deg;C</td></tr></table>",
			tl_s);
		concat(buffer, html);

		sprintf(html,
			"<table class=\"finl\"><tr><td class=\"fl\">XMB :</td>"
			"<td class=\"fv\"><input id=\"fw\" name=\"fa2w\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"6\" size=\"5\" onchange=\"dfX(this.value,1)\"> &deg;C</td></tr></table>",
			ax_s);
		concat(buffer, html);

		{
			const u8 has_b = dfan_engine_tem_boost((int)afl_engine_idx) ? 1 : 0;
			const u8 pm_ui = (afl_piso_modo == AFL_PISO_MODO_BOOST && !has_b) ? AFL_PISO_MODO_SB_C2 : ((afl_piso_modo <= AFL_PISO_MODO_BOOST) ? afl_piso_modo : AFL_PISO_MODO_SB_C2);
			const char *val_s = (pm_ui == AFL_PISO_MODO_BOOST) ? bm_s : pi_s;
			sprintf(html,
				"<table id=\"fboost\" class=\"finl\"><tr><td class=\"fl\">Floor :</td>"
				"<td class=\"fv\" style=\"white-space:nowrap;\">"
				"<select id=\"fa2pmo\" name=\"fa2pmo\" autocomplete=\"off\" style=\"min-width:104px;cursor:pointer;\" onchange=\"dfPMo(this.value)\">"
				"<option value=\"0\"%s>Fixed</option>"
				"<option value=\"1\"%s>SB Pure (C2)</option>"
				"<option value=\"2\"%s>SB + 20s (C3)</option>"
				"<option value=\"3\"%s%s>Boost</option>"
				"</select> "
				"<input id=\"fb\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"5\" size=\"5\" onchange=\"dfB(this.value,1)\"> %%"
				"<input type=\"hidden\" id=\"fa2b_h\" name=\"fa2b\" value=\"%s\">"
				"<input type=\"hidden\" id=\"fa2pi_h\" name=\"fa2pi\" value=\"%s\"></td></tr></table></div>",
				(pm_ui == AFL_PISO_MODO_FIXO)  ? " selected" : "",
				(pm_ui == AFL_PISO_MODO_SB_C2) ? " selected" : "",
				(pm_ui == AFL_PISO_MODO_SB_C3) ? " selected" : "",
				(pm_ui == AFL_PISO_MODO_BOOST) ? " selected" : "", has_b ? "" : " disabled",
				val_s, bm_s, pi_s);
			concat(buffer, html);
		}
		{
			const u8 p2_has_auto = (dfan_engine_count() > 0 && is_auto_ui) ? 1 : 0;
			const u8 p2_m_ui = (afl_ps2_modo <= AFL_PS2_MODO_SYSCON) ? afl_ps2_modo : AFL_PS2_MODO_MANUAL;
			sprintf(html,
				"<table id=\"fps2\" style=\"margin:4px 0 6px 0;border-collapse:collapse;\"><tr>"
				"<td style=\"width:84px;white-space:nowrap;\">PS2 Mode :</td>"
				"<td style=\"white-space:nowrap;\">"
				"<input id=\"fp2\" name=\"fsp0\" type=\"text\" autocomplete=\"off\" value=\"%s\" maxlength=\"5\" size=\"5\" style=\"width:56px;text-align:center;font-family:monospace;\" title=\"Auto SB/Targets: %s%%\" onchange=\"dfP2()\"%s> %% &nbsp;&nbsp; "
				"<select id=\"fa2p2m\" name=\"fa2p2m\" autocomplete=\"off\" style=\"min-width:92px;cursor:pointer;\" onchange=\"dfP2M(this.value)\">"
				"<option value=\"0\"%s%s>Auto (SB)</option>"
				"<option value=\"1\"%s>Manual</option>"
				"<option value=\"2\"%s>SYSCON</option>"
				"</select> <span id=\"fp2w\" style=\"margin-left:8px;font-size:88%%;color:#f59e0b;font-weight:bold;\"></span>"
				"</td></tr></table>",
				p2_s, p2c_s, (p2_m_ui == AFL_PS2_MODO_SYSCON) ? " disabled" : "",
				(p2_m_ui == AFL_PS2_MODO_AUTO) ? " selected" : "", p2_has_auto ? "" : " disabled",
				(p2_m_ui == AFL_PS2_MODO_MANUAL) ? " selected" : "",
				(p2_m_ui == AFL_PS2_MODO_SYSCON) ? " selected" : "");
			concat(buffer, html);
		}
	}

	{
		const u8 is_auto_pg = (af_m_ui == 3U) ? 1 : 0;
		const u8 pg_on      = (is_auto_pg && dfan_engine_tem_purge((int)afl_engine_idx)) ? 1 : 0;
		const u8 av_dis     = (!is_auto_pg || dfan_engine_tem_boost((int)afl_engine_idx)) ? 1 : 0;
		sprintf(html, "<div id=\"fchk\" style=\"margin:3px 0;\"><div style=\"margin-bottom:3px;white-space:nowrap;\"><span id=\"fpgw\"%s><label><input id=\"fa2pg\" name=\"fa2pg\" type=\"checkbox\" value=\"1\"%s%s> Purge (game start &amp; XMB)</label> "
			"<input id=\"fa2pj\" name=\"fa2pj\" type=\"number\" min=\"0\" max=\"300\" step=\"5\" value=\"%u\" style=\"width:46px;text-align:center;\" title=\"Game timeout (s; 0=off)\"%s>s "
			"<input id=\"fa2px\" name=\"fa2px\" type=\"number\" min=\"0\" max=\"300\" step=\"5\" value=\"%u\" style=\"width:44px;text-align:center;\" title=\"XMB timeout (s; 0=off)\"%s>s</span>",
			pg_on ? "" : " class=\"dim\"",
			afl_kiss_purge ? " checked" : "", pg_on ? "" : " disabled",
			(unsigned)afl_purge_jogo_s, pg_on ? "" : " disabled",
			(unsigned)afl_purge_xmb_s,  pg_on ? "" : " disabled");
		concat(buffer, html);
		sprintf(html, " &nbsp;&nbsp;<span id=\"favw\"%s><label title=\"Option C: adjusts targets via SB (<=0.25C/12s); auto-inhibited on V515\">"
			"<input id=\"fa2av\" name=\"fa2av\" type=\"checkbox\" value=\"1\"%s%s> Dynamic Target (SB)</label></span></div>",
			av_dis ? " class=\"dim\"" : "", afl_alvo_var ? " checked" : "", av_dis ? " disabled" : "");
		concat(buffer, html);
		add_checkbox("fa2l", "Save Logs", "<br>", (afl_gravar_logs == 1), buffer);
		concat(buffer, "</div>");
	}
#ifdef OVERCLOCKING
	// Clock por jogo (no lugar do CPU/RSX/FAN Chart, desligado) e os clocks do webMAN (XMB e em jogo), alinhados em grade
	add_checkbox("ckj", "Per-game Clock", "<br>", (webman_config->fa2_clkj == 1), buffer);
	if(get_rsxclock(GPU_CORE_CLOCK))
	{
		concat(buffer, "<table id=\"ctbl\" border=\"0\" cellspacing=\"2\" cellpadding=\"0\"><tr><td style=\"padding-right:6px;\">GPU (XMB):</td><td class=\"fg\">");
		afl_sel_clock(buffer, "", "gc", 50 * (int)(webman_config->gpu_core),  50, 500);
		concat(buffer, "</td><td class=\"fr\">VRAM (XMB):</td><td>");
		afl_sel_clock(buffer, "", "gv", 25 * (int)(webman_config->gpu_vram),  25, 650);
		concat(buffer, "</td></tr><tr><td style=\"padding-right:6px;\">GPU (in-game):</td><td class=\"fg\">");
		afl_sel_clock(buffer, "", "g1", 50 * (int)(webman_config->gpu2_core), 50, 500);
		concat(buffer, "</td><td class=\"fr\">VRAM (in-game):</td><td>");
		afl_sel_clock(buffer, "", "g2", 25 * (int)(webman_config->gpu2_vram), 25, 650);
		concat(buffer, "</td></tr></table>");
	}
#endif
	{
		sprintf(html,
			"<script>(function(){var PA=%i,SB=%i,KP=%i,FL=%i,PM=%i,PM8=%i,PX=%i,CNM=%i,RNM=%i,GCK=%i,DSB=%i,MP=%i,KX2=%i,PMAN=%i,SK=%i,PDEF=%i,PMAX=%i,PIMOD=%i,PIVAL=%i,BSTVAL=%i,BPR=[",
			pa_ui, (int)afl_sb_c100, kp100, fl100, (int)MIN_FANSPEED, (int)MIN_FANSPEED_8BIT, (int)AFL_DEFAULT_MAX_FAN,
			cnm_ui, rnm_ui, gclk_ui, dsb_ui, (int)afl_ps2_pasta_c100, kx2_ui, (int)afl_ps2_modo, (int)AFL_SOMENTE_KISS,
			afl_presets_padrao_idx(), (int)AFL_MAX_PRESETS, (int)afl_piso_modo, (int)afl_piso_c100, (int)afl_boost_max_c100);
		concat(buffer, html);
		for(u8 pi = 0; pi < afl_presets_n; pi++)
		{
			char xs[12], cs[12], rs[12], ts[12], bs[12], p2s[12];
			const afl_preset_t *pr = &afl_presets[pi];
			afl_fmt_c100(xs, pr->xmb_c100); afl_fmt_c100(cs, pr->cell_c100);
			afl_fmt_c100(rs, pr->rsx_c100); afl_fmt_c100(ts, pr->tol_c100);
			afl_fmt_c10 (bs, pr->boost_c100);
			afl_fmt_c10 (p2s, pr->ps2_manual ? pr->ps2_c100 : 0U);
			sprintf(html, "%s['%s',%s,%s,%s,%s,%s,%s,%u,%u,%u,%u]",
				pi ? "," : "", pr->nome, xs, cs, rs, ts, bs, p2s,
				(unsigned)(pr->ps2_manual ? 1 : 0), (unsigned)(pr->padrao ? 1 : 0),
				(unsigned)pr->purge_jogo_s, (unsigned)pr->purge_xmb_s);
			concat(buffer, html);
		}
		concat(buffer, "],ENGF={");
		for(int mi = 0; mi < dfan_engine_count(); mi++)
		{
			sprintf(html, "%s'%s':%u", mi ? "," : "", dfan_engine_nome(mi), dfan_engine_flags(mi));
			concat(buffer, html);
		}
		concat(buffer, "};"
			"function g(i){return document.getElementById(i);}"
			"function gn(nm){var s=document.getElementsByName(nm);return (s&&s.length)?s[0]:null;}"
			"function cl(v,a,b){return v<a?a:(v>b?b:v);}"
			"function n(s,d){var v=parseFloat(String(s).replace(',','.'));return isNaN(v)?d:v;}"
			"function q4(v){return Math.round(v*4)/4;}"
			"function p2pct(p){return Math.round(p*1000/255)/10;}"
			"function pct2p(v){return cl(Math.round(v*255/100),PM8,204);}"
			"function f2(v){return v.toFixed(2);}function f1(v){return v.toFixed(1);}"
			"function t2p(t){if(t<=58)return 0;if(t<=72)return (t-58)/14*76;if(t<=83)return 76+(t-72)/11*24;return 100;}"
			"var TB=41.5,PB=30.0,KX=(PA-PB)*(67.0-TB),P2M=PMAN,PMO=PIMOD,PIV=PIVAL/100.0,BSV=BSTVAL/100.0,DC=0,DR=0;"
			"function calcNm(x,c,r){var lo=Math.min(x-2.5,c,r),hi=Math.max(x,c,r),ini=Math.round(lo),dl=Math.round(hi-lo);if(dl<0)dl=0;return 'P'+ini+'+'+dl;}"
			"function findNm(nm){for(var i=0;i<BPR.length;i++)if(BPR[i][0]===nm)return i;return -1;}"
			"function eqP(q,x,c,r,t,b,p2,pm,kk,hasP,pj,px){return Math.abs(x-q[1])<0.01&&Math.abs(c-q[2])<0.01&&Math.abs(r-q[3])<0.01&&Math.abs(t-q[4])<0.01&&(kk||Math.abs(b-q[5])<0.15)&&(pm==(q[7]==1))&&(!pm||Math.abs(p2-q[6])<0.15)&&(!hasP||(pj==q[9]&&px==q[10]));}"
			"function ps2c(ac,ar,tl){var pb=30.0*(PA/72.0),dsb=DSB/100.0,tbp=42.0+dsb,tm=Math.min(ac+0.45*tl,ar+0.45*tl+1.25)-(MP/100.0);"
			"var pw=Math.round(pb+((KP/100.0)*KX2)/Math.max(8.0,tm-tbp));"
			"var lo=PM,hi=Math.min(dsb>=5.0?50:45,PX);if(lo>hi)lo=hi;"
			"var plo=Math.min(255,Math.floor((lo*255+99)/100)),phi=Math.min(255,Math.floor((hi*255+99)/100));"
			"return p2pct(cl(pw,plo,phi));}"
			"function setP2M(m){P2M=cl(parseInt(m,10)||0,0,2);var h=g('fa2pm');if(h)h.value=(P2M===1)?'1':'0';var s=g('fa2p2m');if(s)s.value=String(P2M);var e=g('fp2');if(e)e.disabled=(P2M===2);}"
			"function getM(){var rs=['t_1','t_2','t_3'];for(var i=0;i<3;i++){var e=g(rs[i]);if(e&&e.checked)return e.value;}return '3';}"
			"function getEng(){var s=g('fa2m');return s?s.value:'';}"
			"function engF(){var m=getEng();return (m&&ENGF[m]!==undefined)?ENGF[m]:0;}"
			"function hasBst(){return !!(engF()&2);}"
			"function hasPg(){return !!(engF()&1);}"
			"function isK(){return !hasBst();}"
			"function isA(){return (getM()==='3');}"
			"function getPgT(){var j=g('fa2pj'),x=g('fa2px');return [cl(parseInt(j?j.value:120,10)||0,0,300),cl(parseInt(x?x.value:30,10)||0,0,300)];}"
			"function snapP(){var mn=gn('manu'),mt=gn('mt'),fl=gn('fa2l'),pg=g('fa2pg'),pj=g('fa2pj'),px=g('fa2px'),ck=gn('ckj'),gc=gn('gc'),gv=gn('gv'),g1=gn('g1'),g2=gn('g2');"
			"var p2e=g('fp2'),ave=g('fa2av');return [getM(),getEng(),PMO,f1(PIV),f1(BSV),ave?(ave.checked?1:0):0,P2M,p2e?p2e.value:'',mn?mn.value:'',mt?mt.value:'',fl?(fl.checked?1:0):0,pg?(pg.checked?1:0):0,pj?pj.value:'',px?px.value:'',ck?(ck.checked?1:0):0,gc?gc.value:'',gv?gv.value:'',g1?g1.value:'',g2?g2.value:''].join('|');}"
			"var INI0=snapP();"
			"function goUrl(u){try{var r=new XMLHttpRequest();r.open('GET',u,true);r.onreadystatechange=function(){if(r.readyState==4)window.location.href='/setup.ps3';};r.send(null);}catch(e){window.location.href=u;}}"
			"function curV(){var x=cl(n(g('fw').value,68.75),50,72),c=cl(n(g('fc').value,69.25),50,72),r=cl(n(g('fr').value,71.75),50,72),t=cl(n(g('ft').value,2),1,4);"
			"var fv=p2pct(pct2p(n(g('fb').value,PMO===3?BSV:PIV)));if(PMO===3)BSV=fv;else PIV=cl(fv,PM,65.1);var bh=g('fa2b_h'),ph=g('fa2pi_h');if(bh)bh.value=f1(BSV);if(ph)ph.value=f1(PIV);var p2=cl(Math.round(n(g('fp2').value,ps2c(c,r,t))*10)/10,PM,100);return [x,c,r,t,BSV,p2];}"
			"function upd(){var v=curV(),x=v[0],c=v[1],r=v[2],t=v[3],b=v[4],p2=v[5],p=pct2p(b),kk=isK(),onA=isA(),och=(snapP()!==INI0);"
			"var pt=getPgT(),nm=calcNm(x,c,r),fi=findNm(nm),ex=(fi>=0&&eqP(BPR[fi],x,c,r,t,b,p2,P2M===1,kk,hasPg(),pt[0],pt[1]));"
			"var sl=g('fa2p');if(sl&&fi>=0&&ex)sl.value=String(fi);"
			"var pa2=ps2c(c,r,t),ep2=g('fp2'),ew=g('fp2w');if(ep2){ep2.title=(P2M===2)?'PS2 controlled by SYSCON table':((P2M===1)?('Manual: '+ep2.value+'% | Recommended SB/Targets: '+f1(pa2)+'%'):('Auto SB/Targets: '+f1(pa2)+'%'));}if(ew){ew.textContent=(P2M===1&&onA&&p2<25.1&&p2<pa2-0.05)?('! Recommended: '+f1(pa2)+'%'):'';}"
			"var bsv=g('fp_sv'),bdl=g('fp_dl'),bsg=g('fa_sv');"
			"if(bsg){bsg.disabled=false;}"
			"if(bsv){if(!onA){bsv.textContent='Update';bsv.disabled=true;}"
			"else if(fi>=0&&!ex){bsv.textContent='Update '+nm;bsv.disabled=false;}"
			"else if(fi<0){bsv.textContent='Create '+nm;bsv.disabled=false;}"
			"else if(fi!=PDEF){bsv.textContent='Update '+nm;bsv.disabled=false;}"
			"else{bsv.textContent='Update';bsv.disabled=true;}}"
			"if(bdl){var si=sl?cl(parseInt(sl.value,10)||0,0,BPR.length-1):0;bdl.disabled=(!onA||BPR.length<=1);bdl.title=(BPR.length<=1)?'Minimum of 1 preset':('Delete '+BPR[si][0]);}}"
			"window.dfP=function(k){k=cl(parseInt(k,10)||0,0,BPR.length-1);var q=BPR[k];"
			"g('fw').value=f2(q[1]);g('fc').value=f2(q[2]);g('fr').value=f2(q[3]);g('ft').value=f2(q[4]);BSV=q[5];if(PMO===3)g('fb').value=f1(BSV);"
			"if(q[7]==1&&q[6]>=PM){setP2M(1);g('fp2').value=f1(q[6]);}else{if(P2M!==2)setP2M(0);g('fp2').value=f1(ps2c(q[2],q[3],q[4]));}"
			"if(g('fa2pj')&&q.length>9)g('fa2pj').value=String(q[9]);if(g('fa2px')&&q.length>10)g('fa2px').value=String(q[10]);upd();};"
			"window.dfSel=function(v){dfP(parseInt(v,10)||0);};"
			"function chkP(isPr){var v=curV(),pt=getPgT(),x=v[0],c=v[1],r=v[2],t=v[3],b=v[4],p2=v[5],pa2=ps2c(c,r,t);"
			"if(isA()&&P2M===1&&p2<25.1&&p2<pa2-0.05){if(!confirm('PS2 Mode at '+f1(p2)+'% is below recommended ('+f1(pa2)+'%). Continue?'))return false;}"
			"if(!isPr||!isA())return true;var nm=calcNm(x,c,r),fi=findNm(nm),ex=(fi>=0&&eqP(BPR[fi],x,c,r,t,b,p2,P2M===1,isK(),hasPg(),pt[0],pt[1]));"
			"if(fi<0&&BPR.length>=PMAX){alert('Maximum limit of '+PMAX+' presets reached. Delete a preset before saving.');return false;}"
			"if(fi>=0&&!ex)return confirm('Preset '+nm+' already exists. Overwrite?');return true;}"
			"function buildU(ppr){var v=curV(),pt=getPgT(),mn=gn('manu'),mt=gn('mt'),fl=gn('fa2l'),pg=g('fa2pg'),ck=gn('ckj'),gc=gn('gc'),gv=gn('gv'),g1=gn('g1'),g2=gn('g2');"
			"var u='/setup.ps3?afsv=1&ppr='+(ppr?'1':'0')+'&temp='+getM()+'&fa2m='+encodeURIComponent(getEng())+'&fa2w='+f2(v[0])+'&step='+f2(v[1])+'&fa2x='+f2(v[2])+'&fa2y='+f2(v[3])+'&fa2b='+f1(BSV)+'&fa2pmo='+PMO+'&fa2pi='+f1(PIV)+'&fsp0='+f1(v[5])+'&fa2pm='+(P2M===1?'1':'0')+'&fa2p2m='+P2M;"
			"if(mn)u+='&manu='+encodeURIComponent(mn.value);if(mt)u+='&mt='+encodeURIComponent(mt.value);"
			"var ave=g('fa2av');if(ave&&ave.checked)u+='&fa2av=1';if(fl&&fl.checked)u+='&fa2l=1';if(pg&&!pg.disabled){if(pg.checked)u+='&fa2pg=1';u+='&fa2pj='+pt[0]+'&fa2px='+pt[1];}if(ck&&ck.checked)u+='&ckj=1';"
			"if(gc)u+='&gc='+gc.value;if(gv)u+='&gv='+gv.value;if(g1)u+='&g1='+g1.value;if(g2)u+='&g2='+g2.value;if(typeof window.p8Query==='function')u+=window.p8Query();return u;}"
			"window.dfSaveCfg=function(){if(!chkP(0))return;goUrl(buildU(0));};"
			"window.dfSaveP=function(){if(!chkP(1))return;goUrl(buildU(1));};"
			"window.dfDelP=function(){if(!isA()||BPR.length<=1)return;var sl=g('fa2p'),si=sl?cl(parseInt(sl.value,10)||0,0,BPR.length-1):0;"
			"if(!confirm('Delete preset '+BPR[si][0]+'?'))return;goUrl('/setup.ps3?pdl='+si);};"
			"window.dfX=function(v,tx){var x=cl(q4(n(v,68.75)),tx?50:58,tx?72:70);"
			"if(tx){g('fw').value=f2(x);upd();return;}"
			"var p=cl(Math.round(PB+KX/Math.max(10,x-TB)),PM8,204);"
			"var c=cl(q4(x+2.5+DC),50,72),r=cl(q4(x+4.0+DR),50,72),t=cl(q4(n(g('ft').value,2)),1,4);"
			"g('fw').value=f2(x);BSV=p2pct(p);if(PMO===3)g('fb').value=f1(BSV);g('fc').value=f2(c);g('fr').value=f2(r);"
			"if(P2M===0)g('fp2').value=f1(ps2c(c,r,t));upd();};"
			"window.dfPMo=function(m){var nm=cl(parseInt(m,10)||0,0,3);if(nm===3&&!hasBst())nm=1;PMO=nm;"
			"var s=g('fa2pmo');if(s)s.value=String(PMO);g('fb').value=f1(PMO===3?BSV:PIV);upd();};"
			"window.dfB=function(v,tx){var lim=(PMO===3)?204:166;var p=tx?cl(Math.round(n(v,PMO===3?BSV:PIV)*255/100),PM8,lim):cl(parseInt(v,10)||65,PM8,lim);"
			"var pv=p2pct(p);if(PMO===3)BSV=pv;else PIV=pv;g('fb').value=f1(pv);"
			"if(tx||PMO!==3){upd();return;}"
			"var x=cl(q4(TB+KX/Math.max(10,p-PB)),58,70),c=cl(q4(x+2.5+DC),50,72),r=cl(q4(x+4.0+DR),50,72),t=cl(q4(n(g('ft').value,2)),1,4);"
			"g('fw').value=f2(x);g('fc').value=f2(c);g('fr').value=f2(r);"
			"if(P2M===0)g('fp2').value=f1(ps2c(c,r,t));upd();};"
			"window.dfM=function(w){var c=cl(q4(n(g('fc').value,69.25)),50,72),r=cl(q4(n(g('fr').value,71.75)),50,72),t=cl(q4(n(g('ft').value,2)),1,4),x=cl(q4(n(g('fw').value,68.75)),50,72);"
			"g('fc').value=f2(c);g('fr').value=f2(r);g('ft').value=f2(t);g('fw').value=f2(x);"
			"if(P2M===0)g('fp2').value=f1(ps2c(c,r,t));upd();};"
			"window.dfP2=function(){var c=n(g('fc').value,69.75),r=n(g('fr').value,71.25),t=n(g('ft').value,2),a=ps2c(c,r,t);"
			"var v=cl(Math.round(n(g('fp2').value,a)*10)/10,PM,100);"
			"g('fp2').value=f1(v);if(P2M===0)setP2M(1);upd();};"
			"window.dfP2M=function(m){var c=n(g('fc').value,69.75),r=n(g('fr').value,71.25),t=n(g('ft').value,2),nm=cl(parseInt(m,10)||0,0,2);"
			"if(nm===0&&(!isA()||!getEng()||getEng()==='NONE'))nm=1;setP2M(nm);if(nm===0)g('fp2').value=f1(ps2c(c,r,t));upd();};"
			"window.dm=function(){var b=g('fauto'),bs=g('fboost'),fb=g('fb'),rb=g('rbst'),pgw=g('fpgw'),pg=g('fa2pg'),pj=g('fa2pj'),px=g('fa2px'),sl=g('fa2p'),ms=g('fa2m');"
			"var onA=isA(),onB=(onA&&hasBst()),onP=(onA&&hasPg());"
			"if(b)b.className=onA?'':'adim';"
			"if(ms)ms.disabled=!onA;if(sl)sl.disabled=!onA;"
			"var pms=g('fa2pmo');if(pms&&pms.options&&pms.options.length>=4){pms.options[3].disabled=!onB;if(!onB&&PMO===3){PMO=1;pms.value='1';if(fb)fb.value=f1(PIV);}}"
			"if(bs)bs.className=onA?'finl':'finl dim';"
			"if(pms)pms.disabled=!onA;if(fb)fb.disabled=!onA;if(rb)rb.disabled=!onA;var avw=g('favw'),ave=g('fa2av'),onAV=(onA&&!onB);if(avw)avw.className=onAV?'':'dim';if(ave)ave.disabled=!onAV;"
			"if(pgw)pgw.className=onP?'':'dim';if(pg)pg.disabled=!onP;if(pj)pj.disabled=!onP;if(px)px.disabled=!onP;var p2s=g('fa2p2m');if(p2s&&p2s.options&&p2s.options.length){var canA=(onA&&getEng()&&getEng()!=='NONE');p2s.options[0].disabled=!canA;if(!canA&&P2M===0)setP2M(1);}"
			"upd();};"
			"var fm=g('fa2p')?g('fa2p').form:null;if(fm){var psb=fm.onsubmit;fm.onsubmit=function(e){if(!chkP(0))return false;return psb?psb.call(this,e):true;};}"
			"var rids=['t_1','t_2','t_3'];for(var j=0;j<3;j++){var re=g(rids[j]);if(re){re.onclick=dm;re.onchange=dm;}}"
			"var wns=['manu','mt','fa2l','ckj','gc','gv','g1','g2'];for(var j=0;j<wns.length;j++){var we=gn(wns[j]);if(we){we.onchange=upd;we.oninput=upd;}}"
			"var pge=g('fa2pg');if(pge){pge.onchange=upd;pge.onclick=upd;}var ave0=g('fa2av');if(ave0){ave0.onchange=upd;ave0.onclick=upd;}"
			"var pje=g('fa2pj'),pxe=g('fa2px');if(pje){pje.onchange=upd;pje.oninput=upd;}if(pxe){pxe.onchange=upd;pxe.oninput=upd;}"
			"dm();})();</script>");
	}
	concat(buffer, "</div>");
}

#if DFAN_HAS_P8 > 0
static void afl_p8_emite_bloco(char *buffer, char *html)
{
	int ei, k, p8f = 1;
	unsigned mi;

	if(BUFFER_SIZE_ALL > 4096 && strlen(buffer) + 8192U >= (size_t)(BUFFER_SIZE_ALL - 4096)) return;
	concat(buffer, "<div id=\"fp8w\" style=\"display:none;\">");
	concat(buffer, strfmt("%sfp8);\"> Engine Setup </a></b><br><div id=\"fp8\"></div>""<input type=\"hidden\" id=\"p8v_h\" name=\"p8v\"><input type=\"hidden\" id=\"p8b_h\" name=\"p8b\"><input type=\"hidden\" id=\"p8m_h\" name=\"p8m\"><input type=\"hidden\" id=\"p8k_h\" name=\"p8k\"></div>", HTML_TOGGLER));

	concat(buffer, "<script>(function(){");
	concat(buffer, "function g(i){return document.getElementById(i);}");
	concat(buffer, "function cl(v,a,b){return v<a?a:(v>b?b:v);}");
	concat(buffer, "function n(s,d){var v=parseFloat(String(s).replace(',','.'));return isNaN(v)?d:v;}");
	concat(buffer, "function fp(v,s){return s===100?(v/100).toFixed(2):String(Math.round(v));}");
	concat(buffer, "var M={");

	for(ei = 0; ei < dfan_engine_count(); ei++)
	{
		const dfan_p8_meta_t *pm;
		const dfan_p8_cfg_t  *pc;
		const char *enm;
		if(!dfan_engine_is_p8(ei)) continue;
		pm  = dfan_engine_p8_meta(ei);
		pc  = dfan_p8_cfg_get(ei);
		enm = dfan_engine_nome(ei);
		if(!pm || !pc || !enm) continue;
		sprintf(html,
			"%s'%s':{t:'%s',b0:%i,b:%i,m0:%u,m:%u,ms:%u,k:%u,l:'%s',mn:[",
			p8f ? "" : ",", enm, pm->titulo,
			(int)pm->bias_def_c100, (int)pc->bias_c100,
			(unsigned)pm->mods_def, (unsigned)pc->mods,
			(unsigned)pm->mods_sep, (unsigned)(pc->lock ? 1U : 0U),
			pm->trava_desc);
		concat(buffer, html);

		for(mi = 0; mi < (unsigned)pm->mods_n && mi < DFAN_P8_MAX_MODS; mi++)
		{
			sprintf(html, "%s'%s'", mi ? "," : "", pm->mod_nomes[mi] ? pm->mod_nomes[mi] : "");
			concat(buffer, html);
		}
		concat(buffer, "],p:[");
		for(k = 0; k < DFAN_P8_COUNT; k++)
		{
			const dfan_p8_param_t *pr = &pm->params[k];
			sprintf(html, "%s['%s','%s',%i,%i,%i,%i,%i,%i]",
				k ? "," : "", pr->nome, pr->unid,
				(int)pr->def_val, (int)pc->p[k],
				(int)pr->min_val, (int)pr->max_val, (int)pr->step_val, (int)pr->scale);
			concat(buffer, html);
		}
		concat(buffer, "],pr:[");
#if DFAN_EMBED_P8_PRESETS_N > 0
		{
			int qi, qf = 1;
			for(qi = 0; qi < DFAN_EMBED_P8_PRESETS_N; qi++)
			{
				const dfan_embed_p8_preset_t *ep8 = &dfan_embed_p8_presets[qi];
				if(dfan_str_cmp_ci(ep8->engine, enm) != 0) continue;
				sprintf(html, "%s['%s',[%i,%i,%i,%i,%i,%i,%i,%i],%i,%u]",
					qf ? "" : ",", ep8->nome,
					(int)ep8->p[0],(int)ep8->p[1],(int)ep8->p[2],(int)ep8->p[3],
					(int)ep8->p[4],(int)ep8->p[5],(int)ep8->p[6],(int)ep8->p[7],
					(int)ep8->bias_c100, (unsigned)ep8->mods);
				concat(buffer, html);
				qf = 0;
			}
		}
#endif
		concat(buffer, "]}");
		p8f = 0;
	}

	concat(buffer, "},E='';");
	concat(buffer, "function dmF(e,k,m){if(e==='PID'){if(k===0)return !(m&1);if(k===1||k===2||k===5)return !(m&2);if(k===3)return !(m&12);return false;}if(e==='TSM'){if(k===1||k===3||k===5)return !(m&1);if(k===6||k===7)return !(m&2);return false;}if(e==='FLC'){if(k===1||k===5)return !(m&2);if(k===4)return !(m&4);if(k===7)return !(m&16);return false;}return false;}");
	concat(buffer, "function lk(e,k,ov,nv){var o=M[e];if(!o||!o.k||ov===0)return;var rt=nv/ov,p=o.p;if(e==='PID'&&k===0){p[1][3]=cl(Math.round(p[1][3]*rt),p[1][4],p[1][5]);p[2][3]=cl(Math.round(p[2][3]*rt),p[2][4],p[2][5]);}else if(e==='PLI'&&k===4){var df=nv-ov;p[3][3]=cl(p[3][3]+df,p[3][4],p[3][5]);p[5][3]=cl(p[5][3]+df,p[5][4],p[5][5]);p[6][3]=cl(p[6][3]+df,p[6][4],p[6][5]);}else if(e==='TSM'&&k===2){p[7][3]=cl(Math.round(p[7][3]*rt),p[7][4],p[7][5]);}else if(e==='TSM'&&k===4){p[5][3]=cl(Math.round(p[5][3]*rt),p[5][4],p[5][5]);}else if(e==='FLC'&&k===2){p[3][3]=cl(Math.round(p[3][3]*rt),p[3][4],p[3][5]);}}");
	concat(buffer, "function ref(){if(!E)return;var o=M[E],k,q,dm,t,r,l,v,s;for(k=0;k<8;k++){q=o.p[k];dm=dmF(E,k,o.m);t=g('p8t'+k);r=g('p8r'+k);l=g('p8l'+k);v=g('p8v'+k);s=g('p8s'+k);if(t){t.value=fp(q[3],q[7]);t.disabled=dm;}if(r){r.value=q[3];r.disabled=dm;}if(l)l.className='p8l'+(dm?' p8dim':'');if(v)v.className='p8v'+(dm?' p8dim':'');if(s)s.className='p8s'+(dm?' p8dim':'');}t=g('p8b');if(t)t.value=(o.b/100).toFixed(2);for(k=0;k<o.mn.length;k++){t=g('p8m'+k);if(t)t.checked=!!(o.m&(1<<k));}t=g('p8k');if(t)t.checked=!!o.k;var a=[];for(k=0;k<8;k++)a.push(o.p[k][3]);var hv=g('p8v_h'),hb=g('p8b_h'),hm=g('p8m_h'),hk=g('p8k_h');if(hv)hv.value=a.join(',');if(hb)hb.value=String(o.b);if(hm)hm.value=String(o.m);if(hk)hk.value=String(o.k);t=g('p8pr');if(t){var pi=-1,j,ok;for(k=0;k<o.pr.length;k++){var pr=o.pr[k];if(pr[2]===o.b&&pr[3]===o.m){ok=1;for(j=0;j<8;j++)if(pr[1][j]!==o.p[j][3]){ok=0;break;}if(ok){pi=k;break;}}}t.value=String(pi);}}");
	concat(buffer, "function ren(){var ms=g('fa2m'),w=g('fp8w'),b=g('fp8');E=(ms&&M[ms.value])?ms.value:'';if(!w||!b)return;if(!E){w.style.display='none';b.innerHTML='';var hv=g('p8v_h');if(hv)hv.value='';return;}w.style.display='';var o=M[E],i,r,c,k,q,h='<div class=fp8h><span>Engine : &nbsp;&nbsp;'+o.t+'</span><button type=button class=fpb onclick=dfSaveCfg()>Save</button></div><div class=fp8r>Parameters : ';");
	concat(buffer, "if(o.pr.length){h+='<select id=p8pr onchange=p8P(this.value)>';for(i=0;i<o.pr.length;i++)h+='<option value='+i+'>@'+E+' '+o.pr[i][0]+'</option>';h+='<option value=-1>Custom</option></select> ';}");
	concat(buffer, "h+='<button type=button class=fpb onclick=p8D()>Default</button> &nbsp;Target Offset: <input id=p8b type=text size=5 value='+(o.b/100).toFixed(2)+' onchange=p8B(this.value)> &deg;C</div><div class=\"fp8r fp8m\">Modules : ';");
	concat(buffer, "for(i=0;i<o.mn.length;i++){if(o.ms>0&&i===o.ms)h+='<span class=fp8sep>|</span>';h+='<label><input id=p8m'+i+' type=checkbox'+((o.m&(1<<i))?' checked':'')+' onclick=p8M('+i+',this.checked)> '+o.mn[i]+'</label>';}");
	concat(buffer, "h+='</div><div class=\"fp8r fp8l\">Lock : <label><input id=p8k type=checkbox'+(o.k?' checked':'')+' onclick=p8L(this.checked)> '+o.l+'</label></div><table class=fp8g>';");
	concat(buffer, "for(r=0;r<4;r++){h+='<tr>';for(c=0;c<2;c++){k=r*2+c;q=o.p[k];h+='<td id=p8l'+k+' class=p8l>'+q[0]+'</td><td id=p8v'+k+' class=p8v><input id=p8t'+k+' type=text value='+fp(q[3],q[7])+' onchange=p8I('+k+',this.value)> '+q[1]+'</td><td id=p8s'+k+' class=p8s><input id=p8r'+k+' type=range min='+q[4]+' max='+q[5]+' step='+q[6]+' value='+q[3]+' oninput=p8S('+k+',this.value) onchange=p8S('+k+',this.value)></td>';}h+='</tr>';}");
	concat(buffer, "h+='</table>';b.innerHTML=h;ref();}");
	concat(buffer, "window.p8S=function(k,v){if(!E)return;var q=M[E].p[k],ov=q[3],nv=cl(Math.round(n(v,ov)),q[4],q[5]);q[3]=nv;lk(E,k,ov,nv);ref();};");
	concat(buffer, "window.p8I=function(k,v){if(!E)return;var q=M[E].p[k],ov=q[3],rw=n(v,q[7]===100?(ov/100):ov),nv=cl(Math.round(rw*(q[7]===100?100:1)),q[4],q[5]);q[3]=nv;lk(E,k,ov,nv);ref();};");
	concat(buffer, "window.p8B=function(v){if(!E)return;var o=M[E],q=Math.round(n(v,o.b/100)*4)/4;o.b=cl(Math.round(q*100),-400,400);ref();};");
	concat(buffer, "window.p8M=function(bit,en){if(!E)return;var o=M[E];if(en)o.m|=(1<<bit);else o.m&=~(1<<bit);ref();};");
	concat(buffer, "window.p8L=function(en){if(!E)return;M[E].k=en?1:0;ref();};");
	concat(buffer, "window.p8D=function(){if(!E)return;var o=M[E],k;for(k=0;k<8;k++)o.p[k][3]=o.p[k][2];o.b=o.b0;o.m=o.m0;o.k=0;ref();};");
	concat(buffer, "window.p8P=function(idx){if(!E)return;var ix=parseInt(idx,10);if(isNaN(ix)||ix<0)return;var o=M[E],q=o.pr[ix],k;if(!q)return;for(k=0;k<8;k++)o.p[k][3]=cl(q[1][k],o.p[k][4],o.p[k][5]);o.b=cl(q[2],-400,400);o.m=q[3];ref();};");
	concat(buffer, "window.p8Query=function(){var ms=g('fa2m'),e=(ms&&M[ms.value])?ms.value:'';if(!e)return '';var o=M[e],a=[],k;for(k=0;k<8;k++)a.push(o.p[k][3]);return '&p8v='+a.join(',')+'&p8b='+o.b+'&p8m='+o.m+'&p8k='+o.k;};");
	concat(buffer, "var ms=g('fa2m');if(ms){var pc=ms.onchange;ms.onchange=function(ev){if(pc)pc.call(this,ev);ren();};}ren();})();</script>");
}
#endif

static void setup_form(char *buffer, char *html)
{
 #ifndef ENGLISH_ONLY
//	char STR_SCAN1[48];//		= "Scan these devices";
	char STR_PSPL[40];//		= "Show PSP Launcher";
	char STR_PS2L[48];//		= "Show PS2 Classic Launcher";
	char STR_RXVID[64];//		= "Show Video sub-folder";
	char STR_LPG[128];//		= "Load last-played game on startup";
	char STR_AUTOB[96];//		= "Check for /dev_hdd0/PS3ISO/AUTOBOOT.ISO on startup";
	char STR_DELAYAB[168];//	= "Delay loading of AUTOBOOT.ISO/last-game (Disc Auto-start)";
	char STR_DEVBL[112];//		= "Enable /dev_blind (writable /dev_flash) on startup";
	char STR_CONTSCAN[120];//	= "Disable content scan on startup";
	char STR_USBPOLL[88];//		= "Disable USB polling";
	char STR_FTPSVC[64];//		= "Disable FTP service";
	char STR_FIXGAME[56];//		= "Disable auto-fix game";
	char STR_COMBOS[88];//		= "Disable all PAD shortcuts";
	char STR_MMCOVERS[72];//	= "Disable multiMAN covers";
	char STR_ACCESS[88];//		= "Disable remote access to FTP/WWW services";
	char STR_NOSETUP[120];//	= "Disable webMAN Setup entry in \"webMAN Games\"";
	char STR_NOSPOOF[96];//		= "Disable firmware version spoofing";
	char STR_NOGRP[104];//		= "Disable grouping of content in \"webMAN Games\"";
	char STR_NOWMDN[112];//		= "Disable startup notification of webMAN on the XMB";
	#ifdef NOSINGSTAR
	static char STR_NOSINGSTAR[48];//	= "Remove SingStar icon";
	#endif
	char STR_AUTO_PLAY[24];//	= "Auto-Play";
	char STR_RESET_USB[48];//	= "Disable Reset USB Bus";
	char STR_TITLEID[128];//	= "Include the ID as part of the title of the game";

	char STR_LANGAMES[96];//	= "Scan for LAN games/videos";
	char STR_ANYUSB[88];//		= "Wait for any USB device to be ready";
	char STR_ADDUSB[136];//		= "Wait additionally for each selected USB device to be ready";
	char STR_DELCFWSYS[144];//	= "Disable CFW syscalls and delete history files at system startup";
	char STR_MEMUSAGE[80];//	= "Plugin memory usage";
	char STR_PLANG[40];//		= "Plugin language";
	char STR_PROFILE[16];//		= "Profile";
	char STR_DEFAULT[32];//		= "Default";
	char STR_COMBOS2[80];//		= "XMB/In-Game PAD SHORTCUTS";
	char STR_FAILSAFE[40];//	= "FAIL SAFE";
	char STR_SHOWTEMP[56];//	= "SHOW TEMP";
	char STR_SHOWIDPS[24];//	= "SHOW IDPS";
	char STR_PREVGAME[64];//	= "PREV GAME";
	char STR_NEXTGAME[56];//	= "NEXT GAME";
	char STR_SHUTDOWN2[32];//	= "SHUTDOWN ";
	char STR_RESTART2[32];//	= "RESTART&nbsp; ";
	#ifdef REMOVE_SYSCALLS
	char STR_DELCFWSYS2[48];//	= "DEL CFW SYSCALLS";
	#endif
	char STR_UNLOADWM[64];//	= "UNLOAD WM";
	char STR_FANCTRL2[48];//	= "CTRL FAN";
	char STR_FANCTRL4[72];//	= "CTRL DYN FAN";
	char STR_FANCTRL5[88];//	= "CTRL MIN FAN";

//	language("STR_SCAN1",     STR_SCAN1,     "Scan these devices");
	language("STR_PSPL",      STR_PSPL,      "Show PSP Launcher");
	language("STR_PS2L",      STR_PS2L,      "Show PS2 Classic Launcher");
	language("STR_RXVID",     STR_RXVID,     "Show Video sub-folder");
	language("STR_LPG",       STR_LPG,       "Load last-played game on startup");
	language("STR_AUTOB",     STR_AUTOB,     "Check for /dev_hdd0/PS3ISO/AUTOBOOT.ISO on startup");
	language("STR_DELAYAB",   STR_DELAYAB,   "Delay loading of AUTOBOOT.ISO/last-game (Disc Auto-start)");
	language("STR_DEVBL",     STR_DEVBL,     "Enable /dev_blind (writable /dev_flash) on startup");
	language("STR_CONTSCAN",  STR_CONTSCAN,  "Disable content scan on startup");
	language("STR_USBPOLL",   STR_USBPOLL,   "Disable USB polling");
	language("STR_FTPSVC",    STR_FTPSVC,    "Disable FTP service");
	language("STR_FIXGAME",   STR_FIXGAME,   "Disable auto-fix game");
	language("STR_COMBOS",    STR_COMBOS,    "Disable all PAD shortcuts");
	language("STR_MMCOVERS",  STR_MMCOVERS,  "Disable multiMAN covers");
	language("STR_ACCESS",    STR_ACCESS,    "Disable remote access to FTP/WWW services");
	language("STR_NOSETUP",   STR_NOSETUP,   "Disable " WM_APPNAME " Setup entry in \"" WM_APPNAME " Games\"");
	language("STR_NOSPOOF",   STR_NOSPOOF,   "Disable firmware version spoofing");
	language("STR_NOGRP",     STR_NOGRP,     "Disable grouping of content in \"" WM_APPNAME " Games\"");
	language("STR_NOWMDN",    STR_NOWMDN,    "Disable startup notification of " WM_APPNAME " on the XMB");
#ifdef NOSINGSTAR
	language("STR_NOSINGSTAR",STR_NOSINGSTAR, "Remove SingStar icon");
#endif
	language("STR_AUTO_PLAY", STR_AUTO_PLAY, "Auto-Play");
	language("STR_RESET_USB", STR_RESET_USB, "Disable Reset USB Bus");
	language("STR_TITLEID",   STR_TITLEID,   "Include the ID as part of the title of the game");

	language("STR_LANGAMES",  STR_LANGAMES,  "Scan for LAN games/videos");
	language("STR_ANYUSB",    STR_ANYUSB,    "Wait for any USB device to be ready");
	language("STR_ADDUSB",    STR_ADDUSB,    "Wait additionally for each selected USB device to be ready");
	language("STR_DELCFWSYS", STR_DELCFWSYS, "Disable CFW syscalls and delete history files at system startup");
	language("STR_MEMUSAGE",  STR_MEMUSAGE,  "Plugin memory usage");
	language("STR_PLANG",     STR_PLANG,     "Plugin language");
	language("STR_PROFILE",   STR_PROFILE,   "Profile");
	language("STR_DEFAULT",   STR_DEFAULT,   "Default");
	language("STR_COMBOS2",   STR_COMBOS2,   "XMB/In-Game PAD SHORTCUTS");
	language("STR_FAILSAFE",  STR_FAILSAFE,  "FAIL SAFE");
	language("STR_SHOWTEMP",  STR_SHOWTEMP,  "SHOW TEMP");
	language("STR_SHOWIDPS",  STR_SHOWIDPS,  "SHOW IDPS");
	language("STR_PREVGAME",  STR_PREVGAME,  "PREV GAME");
	language("STR_NEXTGAME",  STR_NEXTGAME,  "NEXT GAME");
	language("STR_SHUTDOWN2", STR_SHUTDOWN2, "SHUTDOWN ");
	language("STR_RESTART2",  STR_RESTART2,  "RESTART&nbsp; ");
	#ifdef REMOVE_SYSCALLS
	language("STR_DELCFWSYS2",STR_DELCFWSYS2, "DEL CFW SYSCALLS");
	#endif

	language("STR_UNLOADWM", STR_UNLOADWM, "UNLOAD WM");
	language("STR_FANCTRL2", STR_FANCTRL2, "CTRL FAN");
	language("STR_FANCTRL4", STR_FANCTRL4, "CTRL DYN FAN");
	language("STR_FANCTRL5", STR_FANCTRL5, "CTRL MIN FAN");

	close_language();
 #endif
	fast_concat.str = NULL;

	syscalls_removed = CFW_SYSCALLS_REMOVED(TOC);
	if(syscalls_removed)
	{
		concat(buffer, strfmt("<h1>%s</h1>%s", STR_CFWSYSALRD, HTML_RED_SEPARATOR));
	}
	#ifdef COBRA_ONLY
	else if(!cobra_version)
	{
		concat(buffer, strfmt("<h1>%s %s</h1>%s", "Cobra", STR_DISABLED, HTML_RED_SEPARATOR));
	}
	#endif

	u8 value, b, h = is_app_home_onxmb();
	add_html(dat_SETUP_FORM, 0, buffer, html);
	concat(buffer, strfmt(" %s </a></b><br><div id=\"cnt\">"
							"<table width=\"820\" border=\"0\" cellspacing=\"2\" cellpadding=\"0\">"
							"<tr><td width=\"250\">", STR_SCAN2));

	//Scan these devices
	if(!isDir("/dev_hdd0/GAMEZ") && h)
		add_checkbox_line("np", "/dev_hdd0/game", (webman_config->npdrm), buffer);
	add_checkbox_line("u0", drives[1], (webman_config->usb0), buffer);
	add_checkbox_line("u1", drives[2], (webman_config->usb1), buffer);
	add_checkbox_line("u2", drives[3], (webman_config->usb2), buffer);
	add_checkbox_line("u3", drives[4], (webman_config->usb3), buffer);
	add_checkbox_line("u6", drives[5], (webman_config->usb6), buffer);
	add_checkbox_line("u7", drives[6], (webman_config->usb7), buffer);

	if(isDir(drives[13])) add_checkbox_line("x0", drives[13], (webman_config->dev_sd), buffer);
	if(isDir(drives[14])) add_checkbox_line("x1", drives[14], (webman_config->dev_ms), buffer);
	if(isDir(drives[15])) add_checkbox_line("x2", drives[15], (webman_config->dev_cf), buffer);

#ifdef USE_NTFS
	concat(buffer, "<label title=\"internal prepNTFS\">");
	add_checkbox_line("xn", "/dev_ntfs", (webman_config->ntfs), buffer);
#endif

	//Scan for content
	concat(buffer, "<td nowrap valign=top>");

	add_checkbox("ps3", "PLAYSTATION\xC2\xAE\x33"," (", !(webman_config->cmask & PS3), buffer);
	add_checkbox("ap", "/app_home",  h ? "," : ")<br>" , !(webman_config->app_home), buffer);
	if(h)
	{
		add_checkbox("gmi", "GAMEI", ")<br>",  (webman_config->gamei), buffer);
	}

	b = isDir(PS2_CLASSIC_PLACEHOLDER);
	add_checkbox("ps2", "PLAYSTATION\xC2\xAE\x32", " (" ,   !(webman_config->cmask & PS2), buffer);
	if(b) add_checkbox("p2l", STR_PS2L           , ", " ,    (webman_config->ps2l)       , buffer);
#ifdef SPOOF_CONSOLEID
	b = ((eid0_idps[0] & 0x00000000000000FF) <= 0x04); // 0x01 = CECH-A*, 0x02 = CECH-B, 0x03 = CECH-C, 0x04 = CECH-E
	if(b) add_checkbox("b2n", "ps2_netemu"       , ", " ,    (webman_config->ps2emu)     , buffer);
#endif
	add_checkbox("cf2", "Auto CONFIG"            , ")<br>", !(webman_config->ps2config)  , buffer);

#ifdef COBRA_ONLY
	add_checkbox("ps1", "PLAYSTATION\xC2\xAE&nbsp;"  ,     " ("       , !(webman_config->cmask & PS1), buffer);
	add_checkbox("pse", "ps1_netemu"                 ,     ", "       ,  (webman_config->ps1emu)     , buffer);
	add_checkbox("psr", "ps1_bios.bin"               ,     ")<br>"    ,  (webman_config->ps1rom)     , buffer);

	b = (isDir(PSP_LAUNCHER_MINIS) || isDir(PSP_LAUNCHER_REMASTERS));
	add_checkbox("psp", "PLAYSTATION\xC2\xAEPORTABLE", b ? " (" : _BR_, !(webman_config->cmask & PSP), buffer);
	if(b) add_checkbox("psl", STR_PSPL               ,     ")<br>"    ,  (webman_config->pspl)       , buffer);

	add_checkbox("blu", "Blu-ray\xE2\x84\xA2"        ,     " ("       , !(webman_config->cmask & BLU), buffer);
	add_checkbox("rxv", STR_RXVID                    ,     ")<br>"    ,  (webman_config->rxvid)      , buffer);

	add_checkbox("dvd", "DVD "                       ,       STR_VIDLG, !(webman_config->cmask & DVD), buffer);
	concat(buffer, "<br>");
#endif

	#if defined(MOUNT_ROMS)
	b = isDir(PKGLAUNCH_DIR);
	if(b)
		add_checkbox_line("rom", "ROMS",  (webman_config->roms),  buffer);
	else
		concat(buffer, "<br>");
	#endif

	add_checkbox("igf", "wm_ignore.txt", " <button onclick=\"window.location='/edit.ps3" WM_IGNORE_FILES "';return false;\">&#x270D;</button><br>", webman_config->ignore, buffer);

	concat(buffer, "</tr></table>" HTML_BLU_SEPARATOR);

#ifdef COBRA_ONLY
 #ifdef NET_SUPPORT
	//ps3netsvr settings
	char _nd[4], _neth[6], _netp[6], PS3NETSRV[88];
	sprintf(PS3NETSRV, " &nbsp; <a href=\"/net0\" style=\"%s\">PS3NETSRV#1 IP:</a>", HTML_URL_STYLE);

	for(u8 id = 0; id < netsrvs; id++)
	{
		sprintf(_nd, "nd%i", id); sprintf(_neth, "neth%i", id); sprintf(_netp, "netp%i", id);

		add_checkbox(_nd, STR_LANGAMES,  PS3NETSRV, (webman_config->netd[id]), buffer);
		concat(buffer, strfmt(HTML_INPUT("%s", "%s", "15", "16") ":" HTML_PORT("%s", "%i") "<br>",
										_neth, webman_config->neth[id],
										_netp, webman_config->netp[id]));
		++PS3NETSRV[21], ++PS3NETSRV[75];
	}
	add_checkbox_line("nsd", "Scan remote sub-directories", !(webman_config->nsd), buffer);
 #endif
#endif

	//fan control settings (interface unica Dtools AutoFan em /setup.ps3)
	concat(buffer, "</div>" HTML_BLU_SEPARATOR);
	afl_setup_emite_painel(buffer, html);
#if DFAN_HAS_P8 > 0
	afl_p8_emite_bloco(buffer, html);
#endif

	//general settings
	concat(buffer, strfmt("%scfg);\"> " WM_APPNAME " MOD %s </a></b><br><div id=\"cfg\">", HTML_TOGGLER, STR_SETUP));

	add_checkbox("lp", STR_LPG   , " • ",   (webman_config->lastp),  buffer);
	add_checkbox("nb", "BEEP", " • ",      !(webman_config->nobeep), buffer);
#ifdef COBRA_ONLY
	add_checkbox("sn", "No SND0.AT3", " • ", (webman_config->nosnd0), buffer);
#endif
	add_checkbox_line("wp", "wm_proxy", !(webman_config->wm_proxy), buffer);

	add_checkbox_line("ab", STR_AUTOB  , (webman_config->autob), buffer);

	add_checkbox_line("dy", STR_DELAYAB, (webman_config->delay), buffer);

#ifdef NOBD_PATCH
	u8 noBD = ALLOW_NOBD;
	const char *SEP = noBD ? " • " : "<br>";
	add_checkbox( "bl", STR_DEVBL, SEP, (webman_config->blind),  buffer);
	if(noBD) add_checkbox_line("bd", "noBD patch", (webman_config->noBD),   buffer);
#else
	add_checkbox_line( "bl", STR_DEVBL,  (webman_config->blind),  buffer);
#endif

	add_checkbox("wn", STR_NOWMDN, " • ",  (webman_config->wmstart),  buffer);
	add_checkbox_line("mn", "Icon", !(webman_config->msg_icon), buffer);

	concat(buffer, HTML_BLU_SEPARATOR);

	add_checkbox("ft", STR_FTPSVC,   " : ", (webman_config->ftpd) , buffer);
	concat(buffer, strfmt(HTML_PORT("ff", "%i") " • Timeout ", webman_config->ftp_port));

#ifdef AUTO_POWER_OFF
	concat(buffer, strfmt(HTML_NUMBER("tm", "%i", "0", "255") " mins • ", webman_config->ftp_timeout));
	add_checkbox_line("pw", "No Auto Power Off",  !(webman_config->auto_power_off), buffer);
#else
	concat(buffer, strfmt(HTML_NUMBER("tm", "%i", "0", "255") " mins<br>", webman_config->ftp_timeout));
#endif

#ifdef PS3NET_SERVER
	strcopy(html, STR_FTPSVC); char *pos = strcasestr(html, "FTP"); if(pos) {pos[0] = 'N', pos[1] = 'E', pos[2] = 'T';}
	add_checkbox("nd", html,   " : ", (webman_config->netsrvd) , buffer);
	concat(buffer, strfmt(HTML_PORT("netp", "%i") "<br>", webman_config->netsrvp));
#endif

	add_checkbox("bn", STR_ACCESS,  " : ", (webman_config->bind) , buffer);

	char pwd[24]; strncopy(pwd, 20, webman_config->ftp_password);

	concat(buffer, strfmt(	HTML_INPUT("aip", "%s", "15", "16") " Pwd: "
							HTML_PASSW("pwd", "%s", "20", "20") "<br>", webman_config->allow_ip, pwd));

	concat(buffer, HTML_BLU_SEPARATOR);

	add_checkbox_line("pl", STR_USBPOLL, (webman_config->poll) , buffer);
#ifdef COBRA_ONLY
	add_checkbox_line("bus", STR_RESET_USB, (webman_config->bus), buffer);
#endif

#ifdef COBRA_ONLY
	if(c_firmware < 4.53f)
		add_checkbox_line("nsp", STR_NOSPOOF, (webman_config->nospoof), buffer);
#endif

#ifdef PHOTO_GUI
	if(file_exists(LAUNCHPAD_FILE_XML))
		add_checkbox_line("lx", "LaunchPad.xml | PhotoGUI (USB0/PICTURE) | Poll wm_request", !(webman_config->launchpad_xml), buffer);
	else if(payload_ps3hen || cobra_version >= 0x0820)
		add_checkbox_line("lx", "PhotoGUI (USB0/PICTURE) | Poll wm_request", !(webman_config->launchpad_xml), buffer);
#endif

	//game mounting
	sprintf(html, "%s + %s net/ntfs cached ISO", STR_UNMOUNT, STR_DELETE);
	add_checkbox_line("dx", html, (webman_config->deliso), buffer);

#ifdef NOSINGSTAR
	add_checkbox_line("nss", STR_NOSINGSTAR,  (webman_config->noss), buffer);
#endif
//	add_checkbox_line("xp", STR_COMBOS,       (webman_config->nopad), buffer);

#ifdef PKG_HANDLER
	add_checkbox_line("ai", "Auto Install PKG", !(webman_config->auto_install_pkg), buffer); // when NTFS/NET ISO is mounted as /dev_bdvd
#endif
#ifdef UNLOCK_SAVEDATA
	add_checkbox_line("up", "Unlock savedata", (webman_config->unlock_savedata), buffer);
#endif
#ifdef PS3MON_SPRX
	if(file_exists(PS3MON_SPRX))
		add_checkbox_line("pm", "PS3Mon", (webman_config->ps3mon), buffer);
#endif

#ifdef FIX_CLOCK	
	add_checkbox_line("ac", "Auto Fix Clock", (webman_config->auto_fixclock), buffer);
#endif
	add_checkbox_line("qr", "QR", (webman_config->qr_code), buffer);

	//game listing
	concat(buffer, "</div>" HTML_BLU_SEPARATOR);

	add_checkbox_line("rt", STR_MYGAMES, !(webman_config->root), buffer);
	add_checkbox_line("rf", STR_CONTSCAN, (webman_config->refr), buffer);

#ifdef LAUNCHPAD
	b = file_exists(LAUNCHPAD_FILE_XML);
	add_checkbox("ng" , STR_NOGRP,  b ? " & " : _BR_, (webman_config->nogrp  ),       buffer);
	if(b)
		add_checkbox_line("lg" , "LaunchPad.xml",    (webman_config->launchpad_grp), buffer);
#else
	add_checkbox_line("ng" , STR_NOGRP,     (webman_config->nogrp  ), buffer);
#endif

	add_checkbox_line("ns" , STR_NOSETUP,   (webman_config->nosetup), buffer);

	value = webman_config->nocov;
	add_checkbox("nc\" onclick=\"ic.value=(nc.checked)?1:0;", STR_MMCOVERS, " : ", (value == SHOW_ICON0), buffer);

	// icon type
	add_html(dat_ICON_TYPE, value, buffer, html);

#ifndef ENGLISH_ONLY
	//language
	concat(buffer, strfmt(" • %s: ", STR_PLANG));
	add_html(dat_LANGUAGES, webman_config->lang, buffer, html);
#endif
	concat(buffer, "<br>");

	add_checkbox("tid", STR_TITLEID, " • ", (webman_config->tid),  buffer);
	add_checkbox("sfo", "PARAM.SFO", " • ",!(webman_config->use_filename), buffer);

	// info
	#ifndef LITE_EDITION
	add_html(dat_INFO_TAGS, webman_config->info, buffer, html);
	#else
	add_html(dat_INFO_TAGS, webman_config->info & 0xF, buffer, html);
	#endif
	add_html(dat_INFO_MSGS, webman_config->minfo, buffer, html);

#ifdef FIX_GAME
	if(c_firmware >= 4.20f && c_firmware < LATEST_CFW)
	{
		value = webman_config->fixgame;
		add_checkbox("nf", STR_FIXGAME,  " : <select name=\"fm\">", (value == FIX_GAME_DISABLED), buffer);
		add_option_item(0, "Auto"  , (value == FIX_GAME_AUTO), buffer);
		add_option_item(1, "Quick" , (value == FIX_GAME_QUICK), buffer);
		add_option_item(2, "Forced", (value == FIX_GAME_FORCED), buffer);
		concat(buffer, "</select><br>");
	}
#endif

#ifdef PLAY_MUSIC
	add_checkbox("apd", STR_AUTO_PLAY, " • ", (webman_config->autoplay), buffer);
	concat(buffer, "XMB Media: <select name=\"ms\">");
	add_option_item(0, STR_DISABLED, (webman_config->music == 0), buffer);
	add_option_item(1, "Music",      (webman_config->music == 1), buffer);
	add_option_item(2, "Video",      (webman_config->music == 2), buffer);
	if(webman_config->refr)
		add_option_item(3, "unload", (webman_config->music == 3), buffer);
	concat(buffer, "</select><br>");
#else
	add_checkbox_line("apd", STR_AUTO_PLAY, (webman_config->autoplay), buffer);
#endif

#ifndef LITE_EDITION
	add_checkbox("sm\"  accesskey=\"G", "sMAN GUI", " • ", (webman_config->sman), buffer);
	add_checkbox("pg",                  "ProDG",    " • ", (webman_config->prodg), buffer);

	// Force RELOADXMB method instead of reload XMB by logout (new default method)
	concat(buffer, "Reload XMB: <select name=\"rx\">");
	add_option_item(0, STR_DEFAULT,          (webman_config->reloadxmb == 0), buffer);
	add_option_item(1, "Logout + Focus wMM", (webman_config->reloadxmb == 1), buffer);
	add_option_item(2, "RELOADXMB",          (webman_config->reloadxmb == 2), buffer);
	concat(buffer, "</select><br>");
#else
	add_checkbox_line("sm\"  accesskey=\"G", "sMAN GUI", (webman_config->sman), buffer);
#endif

	#ifdef ARTEMIS_PRX
	add_checkbox_line("ar", "Artemis", (webman_config->artemis), buffer);
	#endif
		
	/* Overclocking e Clock por jogo ja exibidos no painel unico Dtools AutoFan acima */

	//general settings
#ifdef SPOOF_CONSOLEID
	concat(buffer, strfmt("%sadv);\"> IDPS & MEM %s </a></b><br><div id=\"adv\">", HTML_TOGGLER, STR_SETUP));
#else
	concat(buffer, strfmt("%sadv);\"> MEM %s </a></b><br><div id=\"adv\">", HTML_TOGGLER, STR_SETUP));
#endif

#ifdef SPOOF_CONSOLEID
	concat(buffer, "<span id='ht'>");

	char *tmp = html;
	sprintf(tmp, "%016llX';vID2.value='%016llX", eid0_idps[0], eid0_idps[1]);

	add_checkbox("id1", "IDPS", " : ", (webman_config->sidps), buffer);
	concat(buffer, strfmt(HTML_INPUT("%s", "%s", "16", "22"), "vID1", webman_config->vIDPS1));
	concat(buffer, strfmt(HTML_INPUT("%s", "%s", "16", "22"), "vID2", webman_config->vIDPS2));
	//sprintf(html, HTML_BUTTON_FMT "<br>", HTML_BUTTON, " ", "onclick=\"if(t=='ht')h();vID2.value=", "1000000000000000"); concat(buffer, html);
	concat(buffer, strfmt(HTML_BUTTON_FMT "<br>", HTML_BUTTON, " ", "onclick=\"if(t=='ht')h();vID1.value=", tmp));

	sprintf(tmp, "%016llX';vPS2.value='%016llX", PSID[0], PSID[1]);

	add_checkbox("id2", "PSID", " : ", (webman_config->spsid), buffer);
	concat(buffer, strfmt(HTML_INPUT("%s", "%s", "16", "22"), "vPS1", webman_config->vPSID1));
	concat(buffer, strfmt(HTML_INPUT("%s", "%s", "16", "22"), "vPS2", webman_config->vPSID2));
	//sprintf(html, HTML_BUTTON_FMT "<br><br>", HTML_BUTTON, " ", "onclick=\"vPS1.value=vPS2.value=", "0000000000000000"); concat(buffer, html);
	//sprintf(html, HTML_BUTTON_FMT, HTML_BUTTON, " ", "onclick=\"if(t=='ht')h();vPS1.value=vPS2.value=", "0000000000000000"); concat(buffer, html);
	concat(buffer, strfmt(HTML_BUTTON_FMT, HTML_BUTTON, " ", "onclick=\"if(t=='ht')h();vPS1.value=", tmp));

	add_html(dat_VIEW_IDPS, 0, buffer, html);
#endif

	//Disable lv1&lv2 peek&poke syscalls (6,7,9,10,36) and delete history files at system startup
#ifdef COBRA_ONLY
	#ifdef REMOVE_SYSCALLS
	add_checkbox("spp", STR_DELCFWSYS, " ", (webman_config->spp & 1), buffer);
	#endif

	//add_checkbox("shh", "Offline [Lock PSN]", _BR_, (webman_config->spp & 2), buffer);
	concat(buffer, " • Offline  : <select name=\"shh\">");
	add_option_item(0, STR_DISABLED, !(webman_config->spp & 6), buffer);

	if(!payload_ps3hen)
		add_option_item(1, "Lock PSN",    (webman_config->spp & 2), buffer);

	#ifdef OFFLINE_INGAME
	add_option_item(2, STR_GAMES,     (webman_config->spp & 4), buffer);
	#endif
	concat(buffer, "</select>");
#endif
	concat(buffer, HTML_BLU_SEPARATOR);
	buffer += strlen(buffer);

#ifndef LITE_EDITION
	//default content profile
	concat(buffer, strfmt("%s : <select name=\"usr\">", STR_PROFILE));
	add_option_item(0 , STR_DEFAULT, (profile == 0) , buffer);
	char profile_id[] = {'1', 0};
	for(u8 usr = 1; usr <= 4; ++usr, ++profile_id[0])
		add_option_item(usr, profile_id, (profile == usr) , buffer);
	add_option_item(5, "*", (profile >= 5) , buffer);

	#ifdef USE_UACCOUNT
	//default user account
	if(!webman_config->uaccount[0]) sprintf(webman_config->uaccount, "%08i", xusers()->GetCurrentUserNumber());

	concat(buffer, strfmt("</select> : <a href=\"%s\">%s</a><select name=\"uacc\">", HDD0_HOME_DIR, HDD0_HOME_DIR + 5));
	{
		int fd;
		if(cellFsOpendir(HDD0_HOME_DIR, &fd) == CELL_FS_SUCCEEDED)
		{
			CellFsDirent dir; u64 read_e;

			while(working && (cellFsReaddir(fd, &dir, &read_e) == CELL_FS_SUCCEEDED) && (read_e > 0))
			{
				if(dir.d_namlen == 8)
					add_string_item(dir.d_name, dir.d_name, IS(dir.d_name, webman_config->uaccount), buffer);
			}
			cellFsClosedir(fd);
		}
	}
	#endif

	#ifdef NOBD_PATCH
	sprintf(html, "</select> &nbsp; %s : [<a href=\"/delete.ps3?wmconfig\">wmconfig</a>] [<a href=\"/delete.ps3?wmtmp\">wmtmp</a>] [<a href=\"/delete.ps3?history\">history</a>] • [<a href=\"/rebuild.ps3\">rebuild</a>] [<a href=\"/recovery.ps3\">recovery</a>]%s<p>", STR_DELETE, ALLOW_NOBD ? " [<a href=\"/nobd.ps3\">noBD</a>]" : ""); concat(buffer, html);
	#else
	sprintf(html, "</select> &nbsp; %s : [<a href=\"/delete.ps3?wmconfig\">wmconfig</a>] [<a href=\"/delete.ps3?wmtmp\">wmtmp</a>] [<a href=\"/delete.ps3?history\">history</a>] • [<a href=\"/rebuild.ps3\">rebuild</a>] [<a href=\"/recovery.ps3\">recovery</a>]<p>", STR_DELETE); concat(buffer, html);
	#endif
#endif

	//memory usage
	sprintf(html, " %s [%iKB]: ", STR_MEMUSAGE, (webman_config->vsh_mc) ? 3072 : (int)(BUFFER_SIZE_ALL / KB)); concat(buffer, html);
	add_html(dat_MEMORY_USAGE, webman_config->foot, buffer, html);

	//memory container
	add_option_item(0,  STR_DEFAULT, (webman_config->vsh_mc == 0)  , buffer);
	add_html(dat_MEM_CONTAINER, webman_config->vsh_mc, buffer, html);

	#ifndef LITE_EDITION
	//Home
	sprintf(html, " : " HTML_INPUT("hurl", "%s", "255", "50") "<p>", webman_config->home_url);
	add_checkbox("hm", STR_HOME, html, webman_config->homeb, buffer);
	#endif

	#ifdef BDVD_REGION
	cobra_read_config(cobra_config);

	cobra_config->bd_video_region = cconfig[4]; // One of BDRegion, or 0 for default
	cobra_config->dvd_video_region = cconfig[5]; // One of DVDRegion or 0 for default
	cobra_config->fan_speed = cconfig[15]; // 0 = SYSCON, 1 = Dynamic Fan Controller, 0x33 to 0xFF = Set manual fan speed

	//BD Region
	concat(buffer, "BD Region: <select id=\"bdr\" name=\"bdr\">");
	add_option_item(0,  STR_DEFAULT, (cobra_config->bd_video_region == 0)  , buffer);
	add_html(dat_BD_REGIONS, cobra_config->bd_video_region, buffer, html);

	//DVD Region
	add_option_item(0,  STR_DEFAULT, (cobra_config->dvd_video_region == 0)  , buffer);
	add_html(dat_DVD_REGIONS, cobra_config->dvd_video_region, buffer, html);
	#endif // #ifdef BDVD_REGION

	#ifdef VIDEO_REC
	add_html(dat_VIDEOREC_FMT, webman_config->rec_video_format, buffer, html);
	add_html(dat_AUDIOREC_FMT, webman_config->rec_audio_format, buffer, html);
	#endif // #ifdef VIDEO_REC

	buffer += strlen(buffer);

	//combos
	sprintf(html, "</div>%scmb);\"> %s </a></b><br><div id=\"cmb\">"
					"<button onclick=\"var cb=$$('cmb').querySelectorAll('input[type=checkbox]');for(i=0;i<cb.length;i++)cb[i].checked=false;return false;\">%s</button>"
					"<table width=\"800\" border=\"0\" cellspacing=\"2\" cellpadding=\"0\"><tr><td nowrap valign=top>", HTML_TOGGLER, STR_COMBOS2, STR_COMBOS); concat(buffer, html);

	#ifdef COBRA_ONLY
	add_checkbox("vs", "VSH MENU",      " : <b>SELECT</b><br>"       , !(webman_config->combo2 & C_VSHMENU), buffer);
	add_checkbox("gm", "GAME MENU",     " : <b>START / L2+R2</b><br>", !(webman_config->combo2 & C_SLAUNCH), buffer);
	#ifdef WM_REQUEST
	add_checkbox("fps","FPS COUNT",     " : <b>L3+R3</b><br>"       ,  !(webman_config->combo  & C_FPSINFO), buffer);
	#endif
	#endif // #ifdef COBRA_ONLY

	#ifdef SYS_ADMIN_MODE
	add_checkbox("adm", "ADMIN/USER MODE", " : <b>L2+R2+&#8710;</b><br>" ,  (webman_config->combo & SYS_ADMIN),  buffer);
	#endif

	add_checkbox("pfs", STR_FAILSAFE, " : <b>SELECT+L3+L2+R2</b><br>"  , !(webman_config->combo & FAIL_SAFE),  buffer);
	add_checkbox("pss", STR_SHOWTEMP, " : <b>SELECT+START</b><br>"     , !(webman_config->combo & SHOW_TEMP),  buffer);
	add_checkbox("ppv", STR_PREVGAME, " : <b>SELECT+L1</b><br>"        , !(webman_config->combo & PREV_GAME),  buffer);
	add_checkbox("pnx", STR_NEXTGAME, " : <b>SELECT+R1</b><br>"        , !(webman_config->combo & NEXT_GAME),  buffer);

	add_checkbox("umt", STR_UNMOUNT, strfmt(" : <b>SELECT+%c</b><br>", (CELL_PAD_CIRCLE_BTN == CELL_PAD_CTRL_CIRCLE) ? 'O' : 'X'), !(webman_config->combo2 & UMNT_GAME), buffer);
	add_checkbox("pgd", "gameDATA",   " : <b>SELECT+&#9633;</b><br>"   , !(webman_config->combo2 & EXTGAMDAT), buffer);

	add_checkbox("pxr", strfmt("%s XML", STR_REFRESH), " : <b>SELECT+L3</b><br>"        , !(webman_config->combo2 & XMLREFRSH), buffer);

	#ifdef VIDEO_REC
	add_checkbox("vrc", "VIDEO REC (in-game)", " : <b>SELECT+R3</b><br>" , !(webman_config->combo2 & VIDRECORD), buffer);
	#endif

#ifdef REX_ONLY
	add_checkbox("pid", STR_SHOWIDPS, strfmt(" : <b>R2+%c</b><br>", (CELL_PAD_CIRCLE_BTN == CELL_PAD_CTRL_CIRCLE) ? 'O' : 'X'), !(webman_config->combo & SHOW_IDPS),  buffer);
	add_checkbox("puw", STR_UNLOADWM,   " : <b>L3+R2+R3</b><br>"  , !(webman_config->combo & UNLOAD_WM),  buffer);
	add_checkbox("psd", STR_SHUTDOWN2,  " : <b>L3+R2+X</b><br>"   , !(webman_config->combo & SHUT_DOWN),  buffer);
	add_checkbox("prs", STR_RESTART2,   " : <b>L3+R2+O</b><br>"   , !(webman_config->combo & RESTARTPS),  buffer);
	#ifdef WM_REQUEST
	add_checkbox("psv", "CUSTOM COMBO", " : <b>R2+&#9633;</b><td>", !(webman_config->combo2 & CUSTOMCMB), buffer);
	#else
	add_checkbox("psv", "BLOCK SERVERS"," : <b>R2+&#9633;</b><td>", !(webman_config->combo2 & CUSTOMCMB), buffer);
	#endif
#else
	#ifdef SPOOF_CONSOLEID
	add_checkbox("pid", STR_SHOWIDPS, strfmt(" : <b>R2+%c</b><br>", (CELL_PAD_CIRCLE_BTN == CELL_PAD_CTRL_CIRCLE) ? 'O' : 'X'), !(webman_config->combo & SHOW_IDPS),  buffer);
	#endif

	#ifdef WM_REQUEST
	add_checkbox("psv", "CUSTOM COMBO", " : <b>R2+&#9633;</b><td>", !(webman_config->combo2 & CUSTOMCMB), buffer);
	#else
	add_checkbox("psv", "BLOCK SERVERS"," : <b>R2+&#9633;</b><td>", !(webman_config->combo2 & CUSTOMCMB), buffer);
	#endif

	add_checkbox("puw", STR_UNLOADWM,   " : <b>L3+R2+R3</b><br>"  , !(webman_config->combo & UNLOAD_WM),  buffer);
	add_checkbox("psd", STR_SHUTDOWN2,  " : <b>L3+R2+X</b><br>"   , !(webman_config->combo & SHUT_DOWN),  buffer);
	add_checkbox("prs", STR_RESTART2,   " : <b>L3+R2+O</b><br>"   , !(webman_config->combo & RESTARTPS),  buffer);
#endif
	add_checkbox("pdf", STR_FANCTRL4,   " : <b>L3+R2+START</b><br>", !(webman_config->combo & DISABLEFC),  buffer);
	add_checkbox("pf1", STR_FANCTRL2,   " : <b>SELECT+&#8593;/&#8595;</b><br>", !(webman_config->combo & MANUALFAN),  buffer);
	add_checkbox("pf2", STR_FANCTRL5,   " : <b>SELECT+&#8592;/&#8594;</b><br>", !(webman_config->combo & MINDYNFAN),  buffer);

#ifdef REMOVE_SYSCALLS
	add_checkbox("psc", STR_DELCFWSYS2, " : <b>R2+&#8710;</b><BR>&nbsp; (", !(webman_config->combo & DISABLESH),  buffer);
	add_checkbox("dsc", "PS3 DISC", " ", (webman_config->dsc), buffer);
	add_checkbox("kcc", "CCAPI", " ",  !(webman_config->keep_ccapi), buffer);

	#ifdef COBRA_ONLY
	concat(buffer, "• PS3MAPI <select name=\"sc8\">");
	add_option_item(1, STR_ENABLED,  (webman_config->sc8mode != PS3MAPI_DISABLED), buffer);
	add_option_item(0, STR_DISABLED, (webman_config->sc8mode == PS3MAPI_DISABLED), buffer);
	concat(buffer, "</select>)<br>");
	#else
	concat(buffer, ")<br>");
	#endif
#endif

#ifdef COBRA_NON_LITE
	#ifdef NET_SUPPORT
	add_checkbox("pn0", "NET0",        " : <b>SELECT+R2+&#9633;</b><br>", !(webman_config->combo2 & MOUNTNET0), buffer);
	add_checkbox("pn1", "NET1",        " : <b>SELECT+L2+&#9633;</b><br>", !(webman_config->combo2 & MOUNTNET1), buffer);
	#endif
	add_checkbox("pdc", STR_DISCOBRA,  " : <b>L3+L2+&#8710;</b><br>", !(webman_config->combo & DISACOBRA),  buffer);
#endif

#ifdef REX_ONLY
	add_checkbox("pr0", STR_RBGMODE,   " : <b>L3+L2+&#9633;</b><br>"    , !(webman_config->combo2 & REBUGMODE), buffer);
	add_checkbox("pr1", STR_RBGNORM,   " : <b>L3+L2+O</b><br>"          , !(webman_config->combo2 & NORMAMODE), buffer);
	add_checkbox("pr2", STR_RBGMENU,   " : <b>L3+L2+X</b><br>"          , !(webman_config->combo2 & DEBUGMENU), buffer);

	if(c_firmware >= 4.65f)
	add_checkbox("p2c", "PS2 CLASSIC", " : <b>SELECT+L2+&#8710;</b><br>", !(webman_config->combo2 & PS2TOGGLE), buffer);
#endif

#ifndef LITE_EDITION
	add_checkbox("p2s", "PS2 SWITCH",  " : <b>SELECT+L2+R2</b><br>"     , !(webman_config->combo2 & PS2SWITCH), buffer);
#endif

#ifdef PKG_HANDLER
	add_checkbox("pkg", "INSTALL PKG", strfmt(" : <b>SELECT+R2+%c</b><br>", (CELL_PAD_CIRCLE_BTN == CELL_PAD_CTRL_CIRCLE) ? 'O' : 'X'), !(webman_config->combo2 & INSTALPKG), buffer);
#endif
	add_checkbox("hom", "GOTO_HOME", " : <b>L2+L3+R3</b><br>"           , !(webman_config->combo & GOTO_HOME), buffer);

	add_checkbox("pld", "PLAY DISC", " : <b>L2+START</b><br>"
						"</tr></table>"                            , !(webman_config->combo2 & PLAY_DISC), buffer);

	// custom combo R2+SQUARE
#if defined(WM_CUSTOM_COMBO) || defined(WM_REQUEST)
	char command[256];

 #ifdef WM_CUSTOM_COMBO
	if( read_file(WM_CUSTOM_COMBO "r2_square", command, 255, 0) == 0)
 #endif
		read_file(WM_COMBO_PATH, command, 255, 0);

	concat(buffer, strfmt("&nbsp; &nbsp;"
							HTML_INPUT("ccbo\" list=\"cmds", "%s", "255", "50")
							#ifdef WM_CUSTOM_COMBO
							"<button onclick=\"window.location='/edit.ps3%s';return false;\">&#x270D;</button>"
							"<br>", command, WM_CUSTOM_COMBO "r2_square"));
							#else
							"<br>", command));
							#endif

	add_html(dat_CUSTOM_COMBOS, 0, buffer, html);

#endif // #if defined(WM_CUSTOM_COMBO) || defined(WM_REQUEST)

	concat(buffer, "</div>");

	//Wait for any USB device to be ready
	concat(buffer, strfmt("%swt);\"> %s </a></b><br><div id=\"wt\">", HTML_TOGGLER, STR_ANYUSB));
	add_html(dat_WAIT_USB_TIME1, webman_config->bootd, buffer, html);

	//Wait additionally for each selected USB device to be ready
	concat(buffer, strfmt(HTML_BLU_SEPARATOR "<u> %s:</u><br>", STR_ADDUSB));
	add_html(dat_WAIT_USB_TIME2, webman_config->boots, buffer, html);

	//concat(buffer, "</div>");

	concat(buffer, strfmt(HTML_RED_SEPARATOR
							"<input type=\"hidden\" name=\"wm_sv\" value=\"1\"/>"
							"<input class=\"bs\" type=\"submit\" accesskey=\"S\" value=\" %s \"/>"
							"<script>function tgl(o){var h=(o.id==='fp8')?'1600px':'500px';o.style.maxHeight=(o.style.maxHeight==h)?'0px':h;}</script>"
							"</form>", STR_SAVE));

#ifndef LITE_EDITION
	#ifdef PKG_HANDLER
	add_html(dat_SETUP_FOOTER, 0, buffer, html);

//	concat(buffer,  HTML_RED_SEPARATOR
//					"<a href=\"http://github.com/aldostools/webMAN-MOD/releases\">" WEBMAN_MOD " - Latest release</a> • "
//					"<a href=\"/install.ps3/dev_hdd0/packages\">Install PKG</a> • "
//					"<a href=\"/install.ps3/dev_hdd0/theme\">Install P3T</a> • "
//					"<a href=\"/install.ps3$\">Add-ons</a><br>"
//					"<a href=\"http://psx-place.com/forums/wMM.126/\">" WEBMAN_MOD " - Info @ PSX-Place</a><br>");
	#else
	concat(buffer,  HTML_RED_SEPARATOR
					"<a href=\"http://ps3.aldostools.org/links.html\">" WEBMAN_MOD " - Latest release</a><br>"
					"<a href=\"http://psx-place.com/forums/wMM.126/\">" WM_APP_VERSION " - Info @ PSX-Place</a><p>");
	#endif
#else
	concat(buffer,  HTML_BLU_SEPARATOR
					WM_APPNAME " - Simple Web Server" EDITION "<p>");
#endif

	concat(buffer, "<div style=\"font-size:90%;opacity:0.9;margin:4px 0;\">" AFL_UI_RODAPE " &bull; " AFL_UI_SIG "</div>");

	// show qr code
	if(webman_config->qr_code)
	{
		qr_code(html, "/setup.ps3", "<hr>", true, buffer);
	}

/*
	#define VSH_GCM_OBJ			0x70A8A8 // 4.53cex
	//#define VSH_GCM_OBJ		0x71A5F8 // 4.46dex

	u32 *gcm_obj0 = VSH_GCM_OBJ + ((u32) 0 << 4);
	u32 *gcm_obj1 = VSH_GCM_OBJ + ((u32) 1 << 4); // offset, pitch, width, height


	_cellGcmIoOffsetToAddress = getNIDfunc("sdk", 0x2a6fba9c, 0);

	void *buf_adr[2];

	if(_cellGcmIoOffsetToAddress)
	{
		_cellGcmIoOffsetToAddress(gcm_obj0[0], &buf_adr[0]);
		_cellGcmIoOffsetToAddress(gcm_obj1[0], &buf_adr[1]); //0x37ee5ac
	}

	sprintf(html, "OFFSET#0: %x, P: %i, W: %i, H: %i, E: %x <br>",
		gcm_obj0[0], gcm_obj0[1], gcm_obj0[2], gcm_obj0[3], buf_adr[0]); concat(buffer, html);

	sprintf(html, "OFFSET#1: %x, P: %i, W: %i, H: %i, E: %x <br>",
		gcm_obj1[0], gcm_obj1[1], gcm_obj1[2], gcm_obj1[3], buf_adr[1]); concat(buffer, html);
*/
}

static u8 afl_v11_migr = 0;

static u8 afl_parse_clk_u8(const char *buf, const char *chave, int passo, u8 atual, u8 *achou)
{
	const char *p = strstr(buf, chave);
	if(!p) return atual;
	p += strlen(chave);
	while(*p == ' ' || *p == '\t') p++;
	if(*p < '0' || *p > '9') return atual;
	int v = 0;
	while(*p >= '0' && *p <= '9' && v < 10000) { v = v * 10 + (int)(*p - '0'); p++; }
	if(v == 0) { if(achou) *achou = 1; return 0; } /* Default salvo explicitamente pelo usuario */
	if(v >= 300 && v <= 1200 && (v % passo) == 0) { if(achou) *achou = 1; return (u8)(v / passo); }
	return atual;
}

static void afl_aplica_emerg_buf(const char *buf)
{
	if(!buf || !buf[0]) return;
	{
		char em_nm[16];
		em_nm[0] = 0;
		afl_parse_token_str(buf, "emerg_nome=", em_nm, (int)sizeof(em_nm));
		if(em_nm[0]) afl_emerg_idx = (u8)dfan_emerg_find_or_default(em_nm);
	}
	const char *et = strstr(buf, "emerg_teste=");
	if(et) afl_emerg_teste = (et[12] == '1') ? 1 : 0;
	const char *ea = strstr(buf, "emerg_atuar=");
	if(ea) afl_emerg_atuar = (ea[12] == '0') ? 0 : 1;
	const char *ed = strstr(buf, "emerg_desl_en=");
	if(ed) afl_emerg_desl_en = (ed[14] == '0') ? 0 : 1;
	if(strstr(buf, "emerg_temp="))
		afl_emerg_temp_c100 = afl_parse_param_c100(buf, "emerg_temp=", 5500U, 8400U, afl_emerg_temp_c100);
	if(strstr(buf, "emerg_desl="))
		afl_emerg_desl_c100 = afl_parse_param_c100(buf, "emerg_desl=", 5800U, 8600U, afl_emerg_desl_c100);
	afl_emerg_sanitiza_cfg();
}

/* Rele apenas os 6 parametros de emergencia do AUTOFAN_PRESETS.txt antes de gravar,
 * preservando edicoes manuais de bancada feitas via FTP ao clicar em [ Salvar ]. */
/* afl_alvos_io_buf unificado em afl_io_scratch[4096] sob afl_io_mtx */

static void afl_emerg_recarrega_txt(void)
{
	if(!file_exists(AFL_PRESETS_ARQ)) return;
	afl_mtx_lock();
	char *buf = afl_io_scratch; _memset(buf, sizeof(afl_io_scratch));
	if(read_file(AFL_PRESETS_ARQ, buf, sizeof(afl_io_scratch) - 1, 0) <= 0) { afl_mtx_unlock(); return; }
	if(!strstr(buf, "emerg_")) { afl_mtx_unlock(); return; }
	const u8  old_i = afl_emerg_idx;
	const u16 old_t = afl_emerg_temp_c100;
	const u16 old_d = afl_emerg_desl_c100;
	const u8  old_x = afl_emerg_teste;
	const u8  old_a = afl_emerg_atuar;
	const u8  old_s = afl_emerg_desl_en;
	afl_aplica_emerg_buf(buf);
	if(old_i != afl_emerg_idx || old_t != afl_emerg_temp_c100 || old_d != afl_emerg_desl_c100 ||
	   old_x != afl_emerg_teste || old_a != afl_emerg_atuar || old_s != afl_emerg_desl_en)
	{
		char dm[80], ts[12], ds[12];
		dfan_emg_init(&afl_emg_st); afl_emg_st_ini = 1;
		afl_base_emg_ativo = 0; afl_emg_estagio = 0; afl_emg_flags = 0;
		afl_fmt_c100(ts, afl_emerg_temp_c100); afl_fmt_c100(ds, afl_emerg_desl_c100);
		snprintf(dm, sizeof(dm), "%s %s/%sC T=%u A=%u S=%u",
			dfan_emerg_nome((int)afl_emerg_idx), ts, ds,
			(unsigned)afl_emerg_teste, (unsigned)afl_emerg_atuar, (unsigned)afl_emerg_desl_en);
		afl_diag_ev('-', dfan_emerg_nome((int)afl_emerg_idx), "EMG_CFG", dm, 2);
	}
	afl_mtx_unlock();
}

static void afl_alvos_grava(void)
{
	/* Fase 6: rele emerg_* do .txt antes de regravar para aplicar edicoes manuais ao clicar [ Salvar ] */
	if(!afl_presets_ok) afl_presets_carrega(0);
	afl_emerg_recarrega_txt();
	afl_perfil_ui = afl_ui_perfil_detecta();
	afl_presets_grava();
}

static void afl_aplica_cfg_buf(const char *buf, bool *achou_v11_o, u8 *achou_clk_o)
{
	afl_owner = 1;
	const char *md = strstr(buf, "modo=");
	if(md) { int mv_af = (int)get_valuen(md, "modo=", 1, 3); if(mv_af >= 1 && mv_af <= 3) afl_af_modo = (u8)mv_af; }
	afl_cell_c100 = afl_parse_param_c100(buf, "alvo_cell=", AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, afl_cell_c100);
	afl_rsx_c100  = afl_parse_param_c100(buf, "alvo_rsx=",  AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, afl_rsx_c100);
	afl_xmb_c100  = afl_parse_param_c100(buf, "alvo_xmb=",  AFL_ALVO_MIN_C100, AFL_ALVO_MAX_C100, afl_xmb_c100);
	afl_tol_c100  = afl_parse_param_c100(buf, "tol=",       AFL_TOL_MIN_C100,  AFL_TOL_MAX_C100,  afl_tol_c100);
	const char *gl = strstr(buf, "gravar_logs=");
	if(gl) { afl_gravar_logs = (gl[12] == '0') ? 0 : 1; if(achou_v11_o) *achou_v11_o = true; }
	afl_boost_max_c100 = afl_parse_param_c100(buf, "boost_max=", AFL_BOOST_MAX_ROT_MIN_C100, AFL_BOOST_MAX_ROT_MAX_C100, afl_boost_max_c100);
	const char *pmo = strstr(buf, "piso_modo=");
	if(pmo) afl_piso_modo = (u8)get_valuen(pmo, "piso_modo=", 0, 3);
	if(strstr(buf, "piso_pct=")) afl_piso_c100 = ((afl_parse_param_c100(buf, "piso_pct=", AFL_PISO_MIN_C100, AFL_PISO_MAX_C100, afl_piso_c100) + 5U) / 10U) * 10U;
	const char *av = strstr(buf, "alvo_var=");
	if(av) afl_alvo_var = (av[9] == '0') ? 0 : 1;
	if(strstr(buf, "ps2_fan="))
		afl_ps2_c100 = afl_parse_param_c100(buf, "ps2_fan=", AFL_PS2_MIN_C100, AFL_PS2_MAX_C100, 0);
	const char *pm = strstr(buf, "ps2_manual=");
	if(pm) { afl_ps2_manual = (pm[11] == '1') ? 1 : 0; afl_ps2_modo = afl_ps2_manual ? AFL_PS2_MODO_MANUAL : AFL_PS2_MODO_AUTO; }
	const char *p2m = strstr(buf, "ps2_modo=");
	if(p2m) { int mv = (int)get_valuen(p2m, "ps2_modo=", 0, 2); afl_ps2_modo = (u8)mv; afl_ps2_manual = (mv == (int)AFL_PS2_MODO_MANUAL) ? 1 : 0; }
	const char *pu = strstr(buf, "perfil_ui=");
	if(pu)
	{
		int pv = (int)get_valuen(pu, "perfil_ui=", 1, AFL_MAX_PRESETS);
		if(pv >= 1 && pv <= (int)afl_presets_n) afl_perfil_ui = (u8)pv;
	}
	{
		char e_nm[16];
		afl_parse_token_str(buf, "engine_nome=", e_nm, (int)sizeof(e_nm));
		if(!e_nm[0]) afl_parse_token_str(buf, "engine=", e_nm, (int)sizeof(e_nm));
		if(!e_nm[0]) afl_parse_token_str(buf, "motor_nome=", e_nm, (int)sizeof(e_nm));
		if(e_nm[0] && dfan_engine_count() > 0 && dfan_engine_find_by_name(e_nm) < 0)
		{
			char dfb[64];
			snprintf(dfb, sizeof(dfb), "engine '%s' ausente -> %s", e_nm, dfan_engine_nome(dfan_engine_default_idx()));
			afl_diag_ev('-', "BASE", "CFG_FALLBACK", dfb, 1);
		}
		afl_engine_idx = (u8)dfan_engine_find_or_default(e_nm);
		afl_engine_sync_flags();
	}
	const char *kp = strstr(buf, "kiss_purge=");
	if(kp) afl_kiss_purge = (kp[11] == '0') ? 0 : 1;
	if(strstr(buf, "purge_jogo_s="))
		afl_purge_jogo_s = afl_parse_param_u16(buf, "purge_jogo_s=", 0U, AFL_PURGE_MAX_S, afl_purge_jogo_s);
	if(strstr(buf, "purge_xmb_s="))
		afl_purge_xmb_s  = afl_parse_param_u16(buf, "purge_xmb_s=",  0U, AFL_PURGE_MAX_S, afl_purge_xmb_s);
	if(strstr(buf, "manual_pct="))
		afl_man_c100 = ((afl_parse_param_c100(buf, "manual_pct=", AFL_MAN_MIN_C100, AFL_MAN_MAX_C100, afl_man_c100) + 5U) / 10U) * 10U;
	if(strstr(buf, "manual_ingame="))
		afl_man_ig_c100 = ((afl_parse_param_c100(buf, "manual_ingame=", 0U, AFL_MAN_IG_MAX_C100, afl_man_ig_c100) + 5U) / 10U) * 10U;
#ifdef OVERCLOCKING
	const char *cj = strstr(buf, "clock_por_jogo=");
	if(cj) webman_config->fa2_clkj = (cj[15] == '1') ? 1 : 0;
	webman_config->gpu_core  = afl_parse_clk_u8(buf, "gpu_xmb=",   50, webman_config->gpu_core,  achou_clk_o);
	webman_config->gpu_vram  = afl_parse_clk_u8(buf, "vram_xmb=",  25, webman_config->gpu_vram,  achou_clk_o);
	webman_config->gpu2_core = afl_parse_clk_u8(buf, "gpu_jogo=",  50, webman_config->gpu2_core, achou_clk_o);
	webman_config->gpu2_vram = afl_parse_clk_u8(buf, "vram_jogo=", 25, webman_config->gpu2_vram, achou_clk_o);
#else
	(void)achou_clk_o;
#endif
	afl_aplica_emerg_buf(buf);
	afl_p8_parse_cfg_buf(buf);
}

static void afl_alvos_carrega(bool instalacao_limpa)
{
	afl_gravar_logs    = 0;
	afl_boost_max_c100 = AFL_BOOST_MAX_ROT_DEF_C100;
	afl_piso_modo      = AFL_PISO_MODO_SB_C2;
	afl_piso_c100      = AFL_PISO_DEF_C100;
	afl_alvo_var       = 1;
	afl_ps2_c100       = 0;
	afl_ps2_manual     = 0;
	afl_ps2_modo       = (dfan_engine_count() > 0) ? AFL_PS2_MODO_AUTO : AFL_PS2_MODO_MANUAL;
	afl_perfil_ui      = 2;
	afl_engine_idx     = (u8)dfan_engine_default_idx();
	afl_emerg_idx       = (u8)dfan_emerg_default_idx();
	afl_emerg_temp_c100 = AFL_EMG_TEMP_DEF_C100;
	afl_emerg_desl_c100 = AFL_EMG_DESL_DEF_C100;
	afl_emerg_teste     = 0;
	afl_emerg_atuar     = 1;
	afl_emerg_desl_en   = 1;
	afl_emerg_boot_desarm = 0;
	afl_engine_sync_flags();
	afl_kiss_purge     = 1;
	afl_purge_jogo_s   = AFL_PURGE_JOGO_DEF_S;
	afl_purge_xmb_s    = AFL_PURGE_XMB_DEF_S;
	afl_man_c100       = (u16)RANGE(webman_config->man_rate, MIN_FANSPEED, 95) * 100U;
	afl_man_ig_c100    = (u16)RANGE(webman_config->man_ingame, 0, 50) * 100U;
	afl_v11_migr       = 0;
	afl_embed_def_aplicar = 0;
	afl_presets_carrega(instalacao_limpa ? 1 : 0);

	if(instalacao_limpa || afl_embed_def_aplicar)
	{
		const int pd_i = afl_presets_padrao_idx();
		afl_xmb_c100       = afl_presets[pd_i].xmb_c100;
		afl_cell_c100      = afl_presets[pd_i].cell_c100;
		afl_rsx_c100       = afl_presets[pd_i].rsx_c100;
		afl_tol_c100       = afl_presets[pd_i].tol_c100;
		afl_boost_max_c100 = afl_presets[pd_i].boost_c100;
		afl_purge_jogo_s   = afl_presets[pd_i].purge_jogo_s;
		afl_purge_xmb_s    = afl_presets[pd_i].purge_xmb_s;
		afl_perfil_ui      = (u8)(pd_i + 1);
#if DFAN_HAS_EMBED_DEFAULTS > 0
		{
			const dfan_embed_defaults_t *ed = &dfan_embed_defaults;
			afl_xmb_c100       = (u16)ed->xmb_c100;
			afl_cell_c100      = (u16)ed->cell_c100;
			afl_rsx_c100       = (u16)ed->rsx_c100;
			afl_tol_c100       = (u16)ed->tol_c100;
			afl_boost_max_c100 = (u16)ed->boost_c100;
			afl_piso_modo      = (u8)ed->piso_modo;
			afl_piso_c100      = (u16)ed->piso_c100;
			afl_alvo_var       = (u8)(ed->alvo_var ? 1 : 0);
			afl_ps2_modo       = (u8)ed->ps2_modo;
			afl_ps2_c100       = (u16)ed->ps2_c100;
			afl_ps2_manual     = (afl_ps2_modo == AFL_PS2_MODO_MANUAL) ? 1 : 0;
			afl_kiss_purge     = (u8)(ed->kiss_purge ? 1 : 0);
			afl_purge_jogo_s   = (u16)ed->purge_jogo_s;
			afl_purge_xmb_s    = (u16)ed->purge_xmb_s;
			afl_gravar_logs    = (u8)(ed->gravar_logs ? 1 : 0);
			afl_man_c100       = (u16)ed->man_c100;
			afl_man_ig_c100    = (u16)ed->man_ig_c100;
			afl_engine_idx     = (u8)dfan_engine_find_or_default(ed->engine_nome);
			afl_emerg_idx       = (u8)dfan_emerg_find_or_default(ed->emerg_nome);
			afl_emerg_temp_c100 = (u16)ed->emerg_temp_c100;
			afl_emerg_desl_c100 = (u16)ed->emerg_desl_c100;
			afl_emerg_teste     = 0; /* boot sempre inicia em producao segura */
			afl_emerg_atuar     = 1;
			afl_emerg_desl_en   = 1;
			afl_emerg_sanitiza_cfg();
			afl_engine_sync_flags();
			afl_af_modo = (ed->modo >= 1U && ed->modo <= 3U) ? (u8)ed->modo : 3U;
			if(afl_af_modo == 2U) { webman_config->fanc = DISABLED; webman_config->man_speed = FAN_AUTO; }
			else if(afl_af_modo == 1U || dfan_engine_count() <= 0) { webman_config->fanc = ENABLED; webman_config->man_speed = afl_pct_c100_to_pwm(afl_man_c100); }
			else { webman_config->fanc = ENABLED; webman_config->man_speed = FAN_AUTO; }
#ifdef OVERCLOCKING
			webman_config->fa2_clkj  = (u8)(ed->clock_jogo ? 1 : 0);
			webman_config->gpu_core  = (u8)(ed->gpu_xmb   / 50U);
			webman_config->gpu_vram  = (u8)(ed->vram_xmb  / 25U);
			webman_config->gpu2_core = (u8)(ed->gpu_jogo  / 50U);
			webman_config->gpu2_vram = (u8)(ed->vram_jogo / 25U);
#endif
		}
#endif
		afl_trava_alvo_xmb();
		if(afl_embed_def_aplicar)
		{
			afl_embed_def_aplicar = 0;
			afl_presets_grava();
		}
		else afl_limpo_boot = 1;
		return;
	}

	afl_cell_c100 = (u16)webman_config->dyn_temp * 100U;
	afl_rsx_c100  = (u16)webman_config->fa2_rsx  * 100U;
	afl_xmb_c100  = (u16)webman_config->fa2_xmb  * 100U;
	afl_tol_c100  = (u16)webman_config->fa2_tol  * 100U;
	bool achou_v11 = false, achou_def = false;
	u8 achou_clk = 0;
	if(file_exists(AFL_PRESETS_ARQ))
	{
		afl_mtx_lock(); char *buf = afl_io_scratch; _memset(buf, sizeof(afl_io_scratch));
		if(read_file(AFL_PRESETS_ARQ, buf, sizeof(afl_io_scratch) - 1, 0) > 0 && strstr(buf, "# @DEF "))
		{
			afl_aplica_cfg_buf(buf, &achou_v11, &achou_clk);
			achou_def = true;
		}
		afl_mtx_unlock();
	}
	/* Migracao unica nao-destrutiva: se AUTOFAN_PRESETS.txt ainda nao tem # @DEF, le do legado AUTOFAN_ALVOS.txt */
	if(!achou_def && file_exists(AFL_ALVOS_ARQ))
	{
		afl_mtx_lock(); char *buf = afl_io_scratch; _memset(buf, sizeof(afl_io_scratch));
		if(read_file(AFL_ALVOS_ARQ, buf, 831, 0) > 0)
		{
			afl_aplica_cfg_buf(buf, &achou_v11, &achou_clk);
			afl_v11_migr = 1;
		}
		afl_mtx_unlock();
	}
	(void)achou_clk;
	/* Auto-desarme no boot: se o console reiniciou com emerg_teste=1, restaura producao 80/83 C */
	if(afl_emerg_teste)
	{
		afl_emerg_teste       = 0;
		afl_emerg_atuar       = 1;
		afl_emerg_desl_en     = 1;
		afl_emerg_temp_c100   = AFL_EMG_TEMP_DEF_C100;
		afl_emerg_desl_c100   = AFL_EMG_DESL_DEF_C100;
		afl_emerg_boot_desarm = 1;
	}
	afl_emerg_sanitiza_cfg();
	if(!achou_v11) afl_v11_migr = 1;
	afl_trava_alvo_xmb();
	afl_perfil_ui = afl_ui_perfil_detecta();
}


static int save_settings(void)
{
	#ifdef COBRA_ONLY
	apply_remaps(); // update remaps on startup / save settngs
	#endif

	#ifdef MUTE_SND0
	mute_snd0(webman_config->nosnd0 != prev_nosnd0);
	#endif

	#ifdef PHOTO_GUI
	photo_gui = !webman_config->launchpad_xml;
	if(photo_gui) { system_call_3(SC_COBRA_SYSCALL8, SYSCALL8_OPCODE_PS3MAPI, PS3MAPI_OPCODE_PHOTO_GUI, (u64)photo_gui); }
	#endif

	#ifdef USE_NTFS
	root_check = true;
	#endif

	afl_alvos_grava();
	return save_file(WM_CONFIG_FILE, (char*)wmconfig, sizeof(WebmanCfg));
}

static void read_settings(void)
{
	afl_salvando = 1;
	_memset(webman_config, sizeof(WebmanCfg));

	webman_config->version = 0x1337;

	webman_config->usb0 = 1;
	webman_config->usb1 = 1;
	//webman_config->usb2 = 0;
	//webman_config->usb3 = 0;
	webman_config->usb6 = 1;
	//webman_config->usb7 = 0;

	//webman_config->dev_sd = 0;
	//webman_config->dev_ms = 0;
	//webman_config->dev_cf = 0;

	#ifdef USE_NTFS
	webman_config->ntfs = 1; // use internal prepNTFS to scan content
	#endif

	#ifdef MOUNT_ROMS
	webman_config->roms = isDir(PKGLAUNCH_DIR); f1_len = webman_config->roms ? 13 : 11;
	#endif

	//webman_config->lastp = 0;       //disable last play
	//webman_config->autob = 0;       //disable check for AUTOBOOT.ISO
	//webman_config->delay = 0;       //don't delay loading of AUTOBOOT.ISO/last-game (Disc Auto-start)

	//webman_config->bootd = 0;       //don't wait for any USB device to be ready
	webman_config->boots = 3;         //wait 3 additional seconds for each selected USB device to be ready

	//webman_config->nogrp = 0;       //group content on XMB
	//webman_config->wmstart = 0;     //enable start up message (webMAN Loaded!)
	//webman_config->tid = 0;         //don't include the ID as part of the title of the game
	//webman_config->nosetup = 0;     //enable webMAN Setup entry in "webMAN Games"

#ifdef COBRA_ONLY
	webman_config->cmask = 0;
#else
	webman_config->cmask = (PSP | PS1 | BLU | DVD);
#endif

	webman_config->poll = 1;             //disable USB polling
	//webman_config->auto_power_off = 0; //enable prevent auto power off

	//webman_config->nopad = 0;       //enable all PAD shortcuts
	//webman_config->nocov = 0;       //enable multiMAN covers    (0 = Use MM covers, 1 = Use ICON0.PNG, 2 = No game icons, 3 = Online Covers)
	//webman_config->nobeep = 0;      //enable beep on reboot / shutdown / disable syscall

	webman_config->fanc     = ENABLED; //fan control enabled
	//webman_config->man_speed = 0;    //0=dynamic fan control mode, >0 set manual fan speed in %
	webman_config->dyn_temp = MY_TEMP; //°C target temperature for dynamic fan control
	webman_config->man_rate = 35;      //% manual fan speed
	webman_config->ps2_rate = 40;      //% ps2 fan speed

	if(payload_ps3hen) webman_config->man_speed = 0x5A; // ps3hen default is 35% manual
/*
	if(payload_ps3hen) 
	{
		webman_config->man_rate = 30;      //% manual fan speed
		webman_config->man_speed = 0x4C; // ps3hen default is 30% manual
	}
*/
	webman_config->minfan = DEFAULT_MIN_FANSPEED; // 25% defined in fancontrol.h
	webman_config->maxfan = DEFAULT_MAX_FANSPEED; // 80% defined in fancontrol.h

	//webman_config->bind = 0;        //enable remote access to FTP/WWW services
	//webman_config->ftpd = 0;        //enable ftp server
	//webman_config->ftp_password  =  "";

	//webman_config->netsrvp  = NETPORT;
	//webman_config->ftp_port = FTPPORT;

	//for(u8 id = 0; id < 5; id++) webman_config->netp[id] = NETPORT; // webman_config->netd[id] = 0; webman_config->neth[id][0] = '\0';

	webman_config->refr = 1;          //Disable content scan on startup (as default)
	//webman_config->foot  = 0;       //Standard (896KB)
	webman_config->vsh_mc = 4;        //Use background VSH Memory Container (allocates 3MB for content scanning)
	webman_config->nospoof = 1;       //don't spoof fw version

	#ifdef MOUNT_GAMEI
	webman_config->gamei = is_app_home_onxmb(); // scan GAMEI
	#endif

	webman_config->pspl = 1;          //Show PSP Launcher
	webman_config->ps2l = 1;          //Show PS2 Classic Launcher

	if(ALLOW_NOBD)
		webman_config->noBD = isNOBD;     //Get initial status for noBD

	//webman_config->ps2emu = 0;      //default PS2 emulator on B/C consoles: 0 = ps2_emu, 1 = ps2_netemu
	//webman_config->ps2config = 0;   //enable auto lookup for PS2 CONFIG

	//webman_config->spp   = 0;       //disable removal of syscalls
	//webman_config->fixgame = FIX_GAME_AUTO;

	//webman_config->sidps = 0;       //spoof IDPS
	//webman_config->spsid = 0;       //spoof PSID

	//webman_config->vIDPS1[0] = webman_config->vIDPS2[0] = 0;
	//webman_config->vPSID1[0] = webman_config->vPSID2[0] = 0;

	//webman_config->bus = 0;         //enable reset USB bus

	//webman_config->autoplay = 0;    //enable global autoplay

	webman_config->combo  =  DISACOBRA; //disable combo for cobra toggle
	webman_config->combo2 = (REBUGMODE|NORMAMODE|DEBUGMENU|PS2SWITCH|VIDRECORD); //disable combos for rebug/ps2 switch/video record

	//webman_config->rec_video_format = CELL_REC_PARAM_VIDEO_FMT_MPEG4_SMALL_512K_30FPS;
	//webman_config->rec_audio_format = CELL_REC_PARAM_AUDIO_FMT_AAC_96K;

	// default user account (used by /copy.ps3 to import .edat, /exdata, /savedata, /trophy)
	//_memset(webman_config->uaccount, 8);

	// set default language
	#ifndef ENGLISH_ONLY
	get_system_language(&webman_config->lang);
	#else
	webman_config->lang = 0; // english
	#endif

	bool save_defaults = (read_file(WM_CONFIG_FILE, (char*)&wmconfig, sizeof(WebmanCfg), DONT_CLEAR_DATA) == 0); // false;

	// read current settings
	//if(file_exists(WM_CONFIG_FILE))
	//	read_file(WM_CONFIG_FILE, (char*)&wmconfig, sizeof(WebmanCfg), DONT_CLEAR_DATA);
	//else
	//	save_defaults = true;

	#ifndef COBRA_ONLY
	webman_config->spp = 0; //disable removal of syscalls on nonCobra
	#else
	if(webman_config->sc8mode < 1 || webman_config->sc8mode >= 4) webman_config->sc8mode = PS3MAPI_DISABLED; // default: disable all syscalls (including sc8)
	#endif

	#ifdef MUTE_SND0
	prev_nosnd0 = webman_config->nosnd0;
	#endif

	// set default autoboot path
	if((webman_config->autoboot_path[0] != '/') && !islike(webman_config->autoboot_path, "http")) strcopy(webman_config->autoboot_path, DEFAULT_AUTOBOOT_PATH);

	// check stored data
	if(webman_config->maxfan < 40) webman_config->maxfan = 80; // % (0xCC)
	if(webman_config->nowarn >  1) webman_config->nowarn = 0;

	webman_config->minfan   = RANGE(webman_config->minfan, MIN_FANSPEED, 95);   // %
	webman_config->maxfan   = RANGE(webman_config->maxfan, 40, 95);   // %
	if(webman_config->minfan > webman_config->maxfan) webman_config->maxfan = webman_config->minfan;

	webman_config->man_rate = RANGE(webman_config->man_rate, MIN_FANSPEED, webman_config->maxfan);       // %
	webman_config->ps2_rate = RANGE(webman_config->ps2_rate, MIN_FANSPEED, webman_config->maxfan); // %
	webman_config->dyn_temp = RANGE(webman_config->dyn_temp, 40, MAX_TEMPERATURE);  //°C

	if(webman_config->fa2_lite != AFL_MARCA)
	{
		if((webman_config->fa2_rsx < AFL_ALVO_MIN) || (webman_config->fa2_rsx > AFL_ALVO_MAX)) webman_config->fa2_rsx = AFL_ALVO_RSX_PADRAO;
		if((webman_config->fa2_xmb < AFL_ALVO_MIN) || (webman_config->fa2_xmb > AFL_ALVO_MAX)) webman_config->fa2_xmb = AFL_ALVO_XMB_PADRAO;
		if((webman_config->fa2_tol < AFL_TOL_MIN)  || (webman_config->fa2_tol > AFL_TOL_MAX))  webman_config->fa2_tol = AFL_TOL_PADRAO;
		if(webman_config->fa2_clkj > 1) webman_config->fa2_clkj = 0;
		webman_config->fa2_lite = AFL_MARCA;
	}
	afl_owner = 1;
	afl_alvos_carrega(save_defaults);
	if(webman_config->fa2_owner != AFL_CFG_OWNER_AF)
	{
		webman_config->fa2_owner = AFL_CFG_OWNER_AF;
		afl_v11_migr = 1;
	}
	webman_config->nowarn = 0;
	webman_config->minfan = AFL_DEFAULT_MIN_FAN;
	webman_config->maxfan = AFL_DEFAULT_MAX_FAN;
	webman_config->chart  = 0;
	webman_config->dyn_temp   = (u8)(afl_cell_c100 / 100U);
	webman_config->man_rate   = (u8)((afl_man_c100    + 50U) / 100U);
	webman_config->man_ingame = (u8)((afl_man_ig_c100 + 50U) / 100U);
	if(afl_af_modo == 2U) { webman_config->fanc = DISABLED; webman_config->man_speed = FAN_AUTO; }
	else if(afl_af_modo == 1U || dfan_engine_count() <= 0) { webman_config->fanc = ENABLED; webman_config->man_speed = afl_pct_c100_to_pwm(afl_man_c100); }
	else { webman_config->fanc = ENABLED; webman_config->man_speed = FAN_AUTO; }
	{
		const u16 ps2_calc_c100 = afl_ps2_calc_c100();
		const u16 max_ps2_c100  = (u16)AFL_DEFAULT_MAX_FAN * 100U;
		afl_ps2_auto_ref_c100 = ps2_calc_c100;
		afl_ps2_sessao_c100   = ps2_calc_c100;
		if(dfan_engine_count() <= 0 && afl_ps2_modo == AFL_PS2_MODO_AUTO) afl_ps2_modo = AFL_PS2_MODO_MANUAL;
		if(afl_ps2_modo == AFL_PS2_MODO_AUTO) afl_ps2_c100 = ps2_calc_c100;
		else if(afl_ps2_c100 < AFL_PS2_MIN_C100 || afl_ps2_c100 > max_ps2_c100) afl_ps2_c100 = (dfan_engine_count() <= 0) ? AFL_PS2_MAN_DEF_C100 : ps2_calc_c100;
		afl_ps2_manual = (afl_ps2_modo == AFL_PS2_MODO_MANUAL) ? 1 : 0;
		webman_config->ps2_rate = (afl_ps2_modo == AFL_PS2_MODO_SYSCON) ? 0 : (u8)((afl_ps2_c100 + 50U) / 100U);
	}
	original_fanc = ENABLED;

#if defined(SPOOF_CONSOLEID)
	get_eid0_idps();
	if(!webman_config->vIDPS1[0] && !webman_config->vIDPS1[1]) {sprintf(webman_config->vIDPS1, "%016llX", IDPS[0]); sprintf(webman_config->vIDPS2, "%016llX", IDPS[1]);}
	if(!webman_config->vPSID1[0] && !webman_config->vPSID1[1]) {sprintf(webman_config->vPSID1, "%016llX", PSID[0]); sprintf(webman_config->vPSID2, "%016llX", PSID[1]);}
#endif

	for(u8 id = 0; id < 5; id++) if(!webman_config->netp[id]) webman_config->netp[id] = NETPORT;

	if(webman_config->netsrvp  < 1)   webman_config->netsrvp = NETPORT;
	if(webman_config->ftp_port < 1 || webman_config->ftp_port == WWWPORT) webman_config->ftp_port = FTPPORT;

#ifdef SYS_ADMIN_MODE
	if(!(webman_config->combo & SYS_ADMIN)) sys_admin = 1; // set admin mode if ADMIN combo L2+R2+TRIANGLE is disabled
#endif

	// settings
	if(save_defaults)
	{
		if(payload_ps3hen) webman_config->refr = 1; //Disable content scan on startup
		webman_config->sman = 1; //default sMAN GUI
		save_settings();
	}
#ifdef PHOTO_GUI
	else
	{
		photo_gui = !webman_config->launchpad_xml;
		if(photo_gui) { system_call_3(SC_COBRA_SYSCALL8, SYSCALL8_OPCODE_PS3MAPI, PS3MAPI_OPCODE_PHOTO_GUI, (u64)photo_gui); }
	}
#endif

#ifndef LITE_EDITION
	profile = webman_config->profile;
#endif

#ifdef VIDEO_REC
	rec_video_format = webman_config->rec_video_format;
	rec_audio_format = webman_config->rec_audio_format;
#endif
	if(afl_v11_migr && !save_defaults) { save_settings(); afl_v11_migr = 0; }
	afl_salvando = 0;
}

static void reset_settings(void)
{
	cellFsUnlink(WM_CONFIG_FILE);
	cellFsUnlink(AFL_ALVOS_ARQ);
	cellFsUnlink(AFL_PRESETS_ARQ);
	read_settings();
}

static void restore_settings(void)
{
	afl_diag_salva(1);
	#ifdef COBRA_ONLY
	unload_vsh_gui();
	#endif


	for(u8 n = 0; n < 4; n++)
		if(active_socket[n]>NONE) {sys_net_abort_socket(active_socket[n], SYS_NET_ABORT_STRICT_CHECK); sclose(&active_socket[n]);}

	if(webman_config->fanc == DISABLED || webman_config->man_speed == FAN_AUTO)
	{
		bool set_ps2mode = (webman_config->fanc == ENABLED) && (afl_ps2_modo != AFL_PS2_MODO_SYSCON) && (webman_config->ps2_rate >= MIN_FANSPEED);

		if(set_ps2mode)
			restore_fan(SET_PS2_MODE); //set ps2 fan control mode
		else
			restore_fan(SYSCON_MODE);  //restore syscon fan control mode
	}

	#ifdef COBRA_ONLY
	sys_map_path(FB_XML, NULL); // hide webMAN Games after reload XMB
	#endif

	#ifdef WM_PROXY_SPRX
	//{sys_map_path(VSH_MODULE_DIR WM_PROXY_SPRX ".sprx", NULL);}
	#endif

	#ifdef AUTO_POWER_OFF
	setAutoPowerOff(false);
	#endif

	#ifdef COBRA_ONLY
	if(cobra_config->fan_speed) cobra_read_config(cobra_config);
	#endif

	#ifdef USE_NTFS
	unmount_all_ntfs_volumes();
	#endif

	working = plugin_active = 0;
	sys_ppu_thread_usleep(500000);
}
