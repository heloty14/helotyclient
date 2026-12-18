// ПАКЕТ: Name Tags. Ники игроков над их тиями, клан под ником.
// Размер текста задаётся в единицах карты, поэтому при сильном зуме ники могут быть мелкими.
#include "../heloty_menu.h"

static int gs_HelotyNameSize = 9; // размер текста
static bool gs_HelotyNameClan = true; // показывать клан
static bool gs_HelotyNameSelf = false; // показывать свой ник

static void HelotyNameTagsWorld(CHelotyMenu &M)
{
	const int Local = M.LocalId();
	const float Size = (float)gs_HelotyNameSize;

	for(int i = 0; i < M.MaxClients(); i++)
	{
		if(!M.PlayerExists(i) || (i == Local && !gs_HelotyNameSelf))
			continue;
		vec2 P;
		if(!M.PlayerPos(i, &P))
			continue;

		const char *pName = M.PlayerName(i);
		const float W = M.TextW(pName, Size);
		M.Label(P.x - W / 2.0f, P.y - 36.0f, Size, pName, 1.0f, 1.0f, 1.0f);

		const char *pClan = M.PlayerClan(i);
		if(gs_HelotyNameClan && pClan && pClan[0])
		{
			const float CS = Size * 0.8f;
			const float CW = M.TextW(pClan, CS);
			M.Label(P.x - CW / 2.0f, P.y - 36.0f + Size, CS, pClan, 0.7f, 0.85f, 1.0f);
		}
	}
}

HELOTY_FEATURE("Name Tags", HCAT_TEE, 0, 0, HelotyNameTagsWorld)

HELOTY_SETTING_INT("Name Tags", "Size", &gs_HelotyNameSize, 6, 16, 1)
HELOTY_SETTING_BOOL("Name Tags", "Clan", &gs_HelotyNameClan)
HELOTY_SETTING_BOOL("Name Tags", "Self", &gs_HelotyNameSelf)
