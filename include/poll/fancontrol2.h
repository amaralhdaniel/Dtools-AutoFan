// ps3-DTOOLS Lite r18: controle unico Dtools AutoFan via poll/fanlite.h (1 Hz)
(void)t1; (void)t2; (void)lasttemp; (void)step_up; (void)stall; (void)smoothstep; (void)delta;
if(is_ingame_first_15_seconds() == false)
{
	afl_passo();
}
