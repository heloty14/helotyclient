// ПАКЕТ: Freeze Timer. Сколько осталось до конца заморозки, с полосой и предупреждением.
// Таймер запускается, когда тия входит в клетку заморозки. Это оценка по времени входа,
// клиент не получает точное время от сервера, поэтому длину фриза задай настройкой.
#include "../heloty_menu.h"

static float gs_HelotyFreezeLen = 3.0f; // сколько длится фриз (сек)
static bool gs_HelotyFreezeWarn = true; // красный мигающий цвет за секунду до конца
static float gs_HelotyFreezeStart = -1.0f; // когда вошли в заморозку (-1 = не во фризе)

static void HelotyFreezeTimerScreen(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos) || !M.IsFreezeAt(Pos))
	{
		gs_HelotyFreezeStart = -1.0f;
		return;
	}

	const float Now = M.Time();
	if(gs_HelotyFreezeStart < 0.0f)
		gs_HelotyFreezeStart = Now;

	float Left = gs_HelotyFreezeLen - (Now - gs_HelotyFreezeStart);
	if(Left < 0.0f)
		Left = 0.0f;
	const float Frac = Left / gs_HelotyFreezeLen;
	const bool Warn = gs_HelotyFreezeWarn && Left < 1.0f;
	const float Blink = 0.6f + 0.4f * sinf(Now * 10.0f);

	float R = 1.0f, G = 1.0f, B = 1.0f;
	if(Warn)
	{
		R = 1.0f;
		G = 0.2f;
		B = 0.2f;
	}

	char aBuf[48];
	str_format(aBuf, sizeof(aBuf), "FREEZE %.1f s", Left);
	const float X = M.ScreenW() / 2.0f - 45.0f;
	const float Y = 40.0f;
	M.Rect(X - 4.0f, Y - 3.0f, 98.0f, 30.0f, 0.0f, 0.0f, 0.0f, 0.5f);
	M.Label(X, Y, 10.0f, aBuf, R, G, B);
	M.Rect(X, Y + 16.0f, 90.0f, 4.0f, 0.2f, 0.2f, 0.2f, 0.8f);
	M.Rect(X, Y + 16.0f, 90.0f * Frac, 4.0f, R, G, B, Warn ? Blink : 1.0f);
}

HELOTY_FEATURE("Freeze Timer", HCAT_MOVEMENT, 0, HelotyFreezeTimerScreen, 0)

HELOTY_SETTING_FLOAT("Freeze Timer", "Freeze length", &gs_HelotyFreezeLen, 1.0f, 5.0f, 0.5f)
HELOTY_SETTING_BOOL("Freeze Timer", "Warn", &gs_HelotyFreezeWarn)
