// ПАКЕТ: Freeze Zones. Подсвечивает клетки с заморозкой вокруг тии (рисуется в мире).
#include "../heloty_menu.h"

static int gs_HelotyFzRadius = 16; // радиус поиска в клетках
static float gs_HelotyFzAlpha = 0.3f; // прозрачность заливки

static void HelotyFreezeZonesWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;

	const int CX = (int)floorf(Pos.x / 32.0f);
	const int CY = (int)floorf(Pos.y / 32.0f);
	const int R = gs_HelotyFzRadius;

	std::vector<IGraphics::CQuadItem> vQuads;
	for(int ty = CY - R; ty <= CY + R; ty++)
	{
		for(int tx = CX - R; tx <= CX + R; tx++)
		{
			const vec2 C(tx * 32.0f + 16.0f, ty * 32.0f + 16.0f);
			if(M.IsFreezeAt(C))
				vQuads.push_back(IGraphics::CQuadItem(tx * 32.0f, ty * 32.0f, 32.0f, 32.0f));
		}
	}
	if(vQuads.empty())
		return;

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	pG->SetColor(0.4f, 0.8f, 1.0f, gs_HelotyFzAlpha);
	pG->QuadsDrawTL(&vQuads[0], (int)vQuads.size());
	pG->QuadsEnd();
}

HELOTY_FEATURE("Freeze Zones", HCAT_RENDER, 0, 0, HelotyFreezeZonesWorld)

HELOTY_SETTING_INT("Freeze Zones", "Radius", &gs_HelotyFzRadius, 6, 30, 2)
HELOTY_SETTING_FLOAT("Freeze Zones", "Alpha", &gs_HelotyFzAlpha, 0.1f, 0.8f, 0.1f)
