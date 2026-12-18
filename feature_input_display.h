// ПАКЕТ: Input Display. Показывает нажатые клавиши движения и огонь/хук внизу по центру.
// Подсвеченная клавиша = зажата. Полезно для разбора прохождений и стримов.
#include "../heloty_menu.h"

struct CHelotyKeyCap
{
	const char *m_pLabel;
	int m_Key;
	float m_X, m_Y, m_W;
};

static const CHelotyKeyCap gs_aHelotyKeys[] = {
	{"W", KEY_W, 16.0f, 0.0f, 14.0f},
	{"A", KEY_A, 0.0f, 16.0f, 14.0f},
	{"S", KEY_S, 16.0f, 16.0f, 14.0f},
	{"D", KEY_D, 32.0f, 16.0f, 14.0f},
	{"SPACE", KEY_SPACE, 0.0f, 32.0f, 46.0f},
	{"LMB", KEY_MOUSE_1, 0.0f, 48.0f, 22.0f},
	{"RMB", KEY_MOUSE_2, 24.0f, 48.0f, 22.0f},
};

static void HelotyInputDisplayScreen(CHelotyMenu &M)
{
	float R, G, B;
	M.Accent(&R, &G, &B);

	const float OriginX = M.ScreenW() / 2.0f - 23.0f;
	const float OriginY = M.ScreenH() - 74.0f;
	for(size_t i = 0; i < sizeof(gs_aHelotyKeys) / sizeof(gs_aHelotyKeys[0]); i++)
	{
		const CHelotyKeyCap &K = gs_aHelotyKeys[i];
		const bool Down = M.KeyDown(K.m_Key);
		const float X = OriginX + K.m_X;
		const float Y = OriginY + K.m_Y;
		if(Down)
			M.Rect(X, Y, K.m_W, 14.0f, R, G, B, 0.9f);
		else
			M.Rect(X, Y, K.m_W, 14.0f, 0.07f, 0.07f, 0.11f, 0.7f);
		const float TW = M.TextW(K.m_pLabel, 6.0f);
		M.Label(X + (K.m_W - TW) / 2.0f, Y + 4.0f, 6.0f, K.m_pLabel, 1.0f, 1.0f, 1.0f);
	}
}

HELOTY_FEATURE("Input Display", HCAT_MISC, 0, HelotyInputDisplayScreen, 0)
