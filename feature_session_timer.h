// ПАКЕТ: Session Timer. Сколько минут ты уже на сервере, внизу слева.
// Таймер сбрасывается при каждом новом подключении.
#include "../heloty_menu.h"

static float gs_HelotySessStart = -1.0f;
static bool gs_HelotySessWasOn = false;

static void HelotySessionScreen(CHelotyMenu &M)
{
	const bool On = M.Connected();
	const float Now = M.Time();
	if(On && (!gs_HelotySessWasOn || gs_HelotySessStart < 0.0f))
		gs_HelotySessStart = Now;
	gs_HelotySessWasOn = On;
	if(!On)
		return;

	const int S = (int)(Now - gs_HelotySessStart);
	char aBuf[32];
	str_format(aBuf, sizeof(aBuf), "Session %02d:%02d", S / 60, S % 60);
	float R, G, B;
	M.Accent(&R, &G, &B);
	M.Label(6.0f, M.ScreenH() - 50.0f, 8.0f, aBuf, R, G, B);
}

HELOTY_FEATURE("Session Timer", HCAT_MISC, 0, HelotySessionScreen, 0)
