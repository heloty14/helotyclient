// ПАКЕТ: Ping Graph. Маленький график пинга в правом нижнем углу (последние ~10 секунд).
// Зелёный = низкий пинг, красный = высокий (полная шкала 300 мс).
#include "../heloty_menu.h"

static std::vector<int> gs_vHelotyPing;
static float gs_HelotyPingNext = 0.0f;

static void HelotyPingGraphScreen(CHelotyMenu &M)
{
	const float Now = M.Time();
	if(Now >= gs_HelotyPingNext)
	{
		gs_HelotyPingNext = Now + 0.1f;
		int P = M.Ping();
		if(P < 0)
			P = 0;
		gs_vHelotyPing.push_back(P);
		if(gs_vHelotyPing.size() > 100)
			gs_vHelotyPing.erase(gs_vHelotyPing.begin());
	}
	if(gs_vHelotyPing.empty())
		return;

	const float X = M.ScreenW() - 110.0f;
	const float Y = M.ScreenH() - 108.0f;
	const float W = 100.0f;
	const float H = 26.0f;

	char aBuf[32];
	str_format(aBuf, sizeof(aBuf), "ping %d ms", gs_vHelotyPing.back());
	M.Rect(X - 2.0f, Y - 12.0f, W + 4.0f, H + 14.0f, 0.07f, 0.07f, 0.11f, 0.8f);
	M.Label(X, Y - 10.0f, 7.0f, aBuf, 1.0f, 1.0f, 1.0f);

	for(size_t i = 0; i < gs_vHelotyPing.size(); i++)
	{
		const float T = std::min((float)gs_vHelotyPing[i] / 300.0f, 1.0f);
		const float Hh = T * H;
		M.Rect(X + (float)i, Y + H - Hh, 1.0f, Hh, T, 1.0f - T, 0.2f, 0.9f);
	}
}

HELOTY_FEATURE("Ping Graph", HCAT_MISC, 0, HelotyPingGraphScreen, 0)
