// ПАКЕТ: Speed Meter. Скорость тии в клетках в секунду внизу слева, с цветной шкалой.
// Чем быстрее летишь, тем краснее текст и длиннее шкала (полная шкала = 30 клеток/сек).
// Работает при включённом предсказании (cl_predict 1, в игре включено по умолчанию).
#include "../heloty_menu.h"

static int gs_HelotySpeedSize = 9; // размер текста
static bool gs_HelotySpeedBar = true; // шкала под текстом

static void HelotySpeedScreen(CHelotyMenu &M)
{
	CCharacterCore Core;
	if(!M.PredictCore(&Core))
		return;

	const float Speed = length(Core.m_Vel) * 50.0f / 32.0f; // 50 тиков в секунду, 32 единицы в клетке
	const float T = std::min(Speed / 30.0f, 1.0f);
	const float X = 10.0f;
	const float Y = M.ScreenH() - 24.0f;
	const float Size = (float)gs_HelotySpeedSize;

	char aBuf[32];
	str_format(aBuf, sizeof(aBuf), "%.1f t/s", Speed);
	M.Label(X, Y, Size, aBuf, 1.0f, 1.0f - 0.5f * T, 1.0f - 0.9f * T);

	if(gs_HelotySpeedBar)
	{
		M.Rect(X, Y + Size + 2.0f, 60.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.5f);
		M.Rect(X, Y + Size + 2.0f, 60.0f * T, 3.0f, 1.0f, 1.0f - 0.5f * T, 0.2f, 0.9f);
	}
}

HELOTY_FEATURE("Speed Meter", HCAT_MOVEMENT, 0, HelotySpeedScreen, 0)

HELOTY_SETTING_INT("Speed Meter", "Size", &gs_HelotySpeedSize, 6, 16, 1)
HELOTY_SETTING_BOOL("Speed Meter", "Bar", &gs_HelotySpeedBar)
