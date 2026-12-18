// ПАКЕТ: Auto Reconnect. Если связь с сервером пропала, через заданное время
// пробует переподключиться командой reconnect и повторяет, пока не получится.
// ВНИМАНИЕ: выключи функцию ПЕРЕД тем, как сам выйдешь с сервера, иначе она
// подключит тебя обратно. По умолчанию функция выключена (включи кнопкой в меню).
#include "../heloty_menu.h"

static int gs_HelotyRecDelay = 3; // через сколько секунд пробовать снова
static bool gs_HelotyRecInit = false;
static bool gs_HelotyRecWasOnline = false;
static bool gs_HelotyRecLost = false; // связь потеряна, ждём восстановления
static float gs_HelotyRecAt = -1.0f; // когда следующая попытка (-1 = не ждём)

static void HelotyAutoReconnectScreen(CHelotyMenu &M)
{
	const bool Online = M.Connected();
	const float Now = M.Time();

	if(!gs_HelotyRecInit)
	{
		gs_HelotyRecInit = true;
		gs_HelotyRecWasOnline = Online;
	}

	if(Online)
	{
		gs_HelotyRecLost = false;
		gs_HelotyRecAt = -1.0f;
	}
	else if(gs_HelotyRecWasOnline)
	{
		// только что потеряли связь
		gs_HelotyRecLost = true;
		gs_HelotyRecAt = Now + (float)gs_HelotyRecDelay;
	}
	gs_HelotyRecWasOnline = Online;

	if(gs_HelotyRecLost && !Online && M.Offline() && gs_HelotyRecAt > 0.0f && Now >= gs_HelotyRecAt)
	{
		M.Exec("reconnect");
		gs_HelotyRecAt = Now + (float)gs_HelotyRecDelay; // если не выйдет, попробуем через delay секунд
	}

	if(gs_HelotyRecLost && !Online)
	{
		char aBuf[48];
		str_format(aBuf, sizeof(aBuf), "Reconnecting in %d s", (int)std::max(0.0f, gs_HelotyRecAt - Now) + 1);
		const float TW = M.TextW(aBuf, 9.0f);
		float R, G, B;
		M.Accent(&R, &G, &B);
		M.Rect(M.ScreenW() / 2.0f - TW / 2.0f - 6.0f, 60.0f, TW + 12.0f, 14.0f, 0.07f, 0.07f, 0.11f, 0.85f);
		M.Label(M.ScreenW() / 2.0f - TW / 2.0f, 62.0f, 9.0f, aBuf, R, G, B);
	}
}

HELOTY_FEATURE("Auto Reconnect", HCAT_MISC, 0, HelotyAutoReconnectScreen, 0)

HELOTY_SETTING_INT("Auto Reconnect", "Delay (s)", &gs_HelotyRecDelay, 1, 15, 1)
