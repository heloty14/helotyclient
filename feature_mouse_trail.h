// ПАКЕТ: Mouse Trail. След курсора в меню: цветные точки, которые гаснут за долю секунды.
// Работает только когда меню открыто (Right Shift).
#include "../heloty_menu.h"

static float gs_HelotyMtLife = 0.4f; // сколько живёт точка (сек)
static float gs_HelotyMtSize = 6.0f; // размер точки

struct CHelotyMtPoint
{
	vec2 m_Pos;
	float m_Born;
};
static std::vector<CHelotyMtPoint> gs_vHelotyMt;

static void HelotyMouseTrailScreen(CHelotyMenu &M)
{
	if(!M.MenuOpen())
	{
		gs_vHelotyMt.clear();
		return;
	}

	const float Now = M.Time();
	CHelotyMtPoint P;
	P.m_Pos = M.MenuMouse();
	P.m_Born = Now;
	if(gs_vHelotyMt.empty() || distance(gs_vHelotyMt.back().m_Pos, P.m_Pos) > 0.5f)
		gs_vHelotyMt.push_back(P);

	size_t Old = 0;
	while(Old < gs_vHelotyMt.size() && Now - gs_vHelotyMt[Old].m_Born > gs_HelotyMtLife)
		Old++;
	if(Old > 0)
		gs_vHelotyMt.erase(gs_vHelotyMt.begin(), gs_vHelotyMt.begin() + Old);
	if(gs_vHelotyMt.empty())
		return;

	float R, G, B;
	M.Accent(&R, &G, &B);
	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	for(size_t i = 0; i < gs_vHelotyMt.size(); i++)
	{
		const float Age = (Now - gs_vHelotyMt[i].m_Born) / gs_HelotyMtLife;
		const float S = gs_HelotyMtSize * (1.0f - Age);
		pG->SetColor(R, G, B, 0.8f * (1.0f - Age));
		IGraphics::CQuadItem Dot(gs_vHelotyMt[i].m_Pos.x - S / 2.0f, gs_vHelotyMt[i].m_Pos.y - S / 2.0f, S, S);
		pG->QuadsDrawTL(&Dot, 1);
	}
	pG->QuadsEnd();
}

HELOTY_FEATURE("Mouse Trail", HCAT_MENU, 0, HelotyMouseTrailScreen, 0)

HELOTY_SETTING_FLOAT("Mouse Trail", "Life (s)", &gs_HelotyMtLife, 0.1f, 1.0f, 0.1f)
HELOTY_SETTING_FLOAT("Mouse Trail", "Size", &gs_HelotyMtSize, 2.0f, 12.0f, 1.0f)
