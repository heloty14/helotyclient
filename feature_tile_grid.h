// ПАКЕТ: Tile Grid. Сетка клеток карты вокруг тии (рисуется в мире).
#include "../heloty_menu.h"

static int gs_HelotyGridRadius = 20; // радиус в клетках
static float gs_HelotyGridAlpha = 0.12f; // прозрачность линий

static void HelotyTileGridLine(IGraphics *pG, vec2 A, vec2 B, float Width)
{
	vec2 D = B - A;
	const float Len = length(D);
	if(Len < 0.001f)
		return;
	D = D / Len;
	const vec2 N = vec2(-D.y, D.x) * (Width * 0.5f);
	IGraphics::CFreeformItem Item(A.x - N.x, A.y - N.y, A.x + N.x, A.y + N.y, B.x - N.x, B.y - N.y, B.x + N.x, B.y + N.y);
	pG->QuadsDrawFreeform(&Item, 1);
}

static void HelotyTileGridWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;

	const int CX = (int)floorf(Pos.x / 32.0f);
	const int CY = (int)floorf(Pos.y / 32.0f);
	const int R = gs_HelotyGridRadius;

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	pG->SetColor(1.0f, 1.0f, 1.0f, gs_HelotyGridAlpha);
	for(int k = CX - R; k <= CX + R + 1; k++)
	{
		const float X = k * 32.0f;
		HelotyTileGridLine(pG, vec2(X, (CY - R) * 32.0f), vec2(X, (CY + R + 1) * 32.0f), 0.6f);
	}
	for(int k = CY - R; k <= CY + R + 1; k++)
	{
		const float Y = k * 32.0f;
		HelotyTileGridLine(pG, vec2((CX - R) * 32.0f, Y), vec2((CX + R + 1) * 32.0f, Y), 0.6f);
	}
	pG->QuadsEnd();
}

HELOTY_FEATURE("Tile Grid", HCAT_RENDER, 0, 0, HelotyTileGridWorld)

HELOTY_SETTING_INT("Tile Grid", "Radius", &gs_HelotyGridRadius, 8, 40, 4)
HELOTY_SETTING_FLOAT("Tile Grid", "Alpha", &gs_HelotyGridAlpha, 0.05f, 0.4f, 0.05f)
