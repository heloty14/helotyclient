// ПАКЕТ: Night Tint. Синеватая ночная дымка поверх экрана.
#include "../heloty_menu.h"

static float gs_HelotyNightStrength = 0.28f; // насколько тёмная дымка

static void HelotyNightScreen(CHelotyMenu &M)
{
	// цвет и прозрачность (r, g, b, a)
	M.Rect(0.0f, 0.0f, M.ScreenW(), M.ScreenH(), 0.03f, 0.06f, 0.22f, gs_HelotyNightStrength);
}

HELOTY_FEATURE("Night Tint", HCAT_RENDER, 0, HelotyNightScreen, 0)

// Настройки (окно по ПКМ на кнопке в меню)
HELOTY_SETTING_FLOAT("Night Tint", "Strength", &gs_HelotyNightStrength, 0.05f, 0.70f, 0.05f)
