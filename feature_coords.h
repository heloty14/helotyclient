// ПАКЕТ: Coords. Твои координаты в клетках карты в левом верхнем углу.
// Удобно, чтобы запоминать места на карте и сверяться с редактором карт.
#include "../heloty_menu.h"

static int gs_HelotyCoordsDecimals = 1; // знаков после запятой
static int gs_HelotyCoordsSize = 8; // размер текста

static void HelotyCoordsScreen(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;

	char aBuf[64];
	str_format(aBuf, sizeof(aBuf), "X: %.*f  Y: %.*f", gs_HelotyCoordsDecimals, Pos.x / 32.0f, gs_HelotyCoordsDecimals, Pos.y / 32.0f);
	M.Label(6.0f, 4.0f, (float)gs_HelotyCoordsSize, aBuf, 1.0f, 1.0f, 1.0f);
}

HELOTY_FEATURE("Coords", HCAT_MISC, 0, HelotyCoordsScreen, 0)

HELOTY_SETTING_INT("Coords", "Decimals", &gs_HelotyCoordsDecimals, 0, 2, 1)
HELOTY_SETTING_INT("Coords", "Size", &gs_HelotyCoordsSize, 6, 14, 1)
