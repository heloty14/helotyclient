// ПАКЕТ: Tee Info. Панель в правом нижнем углу: твой ник, клан, пинг и ID.
// Страну клиент DDNet 16.5 отдаёт не везде, поэтому её здесь нет.
#include "../heloty_menu.h"

static bool gs_HelotyTeeInfoId = true; // показывать ID

static void HelotyTeeInfoScreen(CHelotyMenu &M)
{
	const int Id = M.LocalId();
	if(Id < 0)
		return;

	char aLines[4][64];
	int n = 0;
	str_format(aLines[n++], sizeof(aLines[0]), "Name: %s", M.PlayerName(Id));
	const char *pClan = M.PlayerClan(Id);
	if(pClan && pClan[0])
		str_format(aLines[n++], sizeof(aLines[0]), "Clan: %s", pClan);
	const int Ping = M.Ping();
	if(Ping >= 0)
		str_format(aLines[n++], sizeof(aLines[0]), "Ping: %d ms", Ping);
	if(gs_HelotyTeeInfoId)
		str_format(aLines[n++], sizeof(aLines[0]), "ID: %d", Id);

	float MaxW = 0.0f;
	for(int i = 0; i < n; i++)
		MaxW = std::max(MaxW, M.TextW(aLines[i], 8.0f));

	const float H = 11.0f * (float)n + 4.0f;
	const float X = M.ScreenW() - MaxW - 16.0f;
	const float Y = M.ScreenH() - 14.0f - H;
	float R, G, B;
	M.Accent(&R, &G, &B);
	M.Rect(X, Y, MaxW + 12.0f, H, 0.07f, 0.07f, 0.11f, 0.8f);
	M.Rect(X, Y, 2.0f, H, R, G, B, 1.0f);
	for(int i = 0; i < n; i++)
		M.Label(X + 6.0f, Y + 2.0f + 11.0f * (float)i, 8.0f, aLines[i], 1.0f, 1.0f, 1.0f);
}

HELOTY_FEATURE("Tee Info", HCAT_TEE, 0, HelotyTeeInfoScreen, 0)

HELOTY_SETTING_BOOL("Tee Info", "Show ID", &gs_HelotyTeeInfoId)
