// ПАКЕТ: Crosshair. Прицел в точке, куда смотрит курсор (рисуется в мире), цвет = тема меню.
// Показывает направление крюка на расстоянии от тии.
#include "../heloty_menu.h"

static float gs_HelotyCrossDist = 80.0f; // расстояние от тии до прицела
static float gs_HelotyCrossSize = 6.0f; // половина размера креста

static void HelotyCrossLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

static void HelotyCrosshairWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;
	vec2 Aim;
	if(!M.AimVec(&Aim))
		return;

	const vec2 C = Pos + normalize(Aim) * gs_HelotyCrossDist;
	const float S = gs_HelotyCrossSize;
	float R, G, B;
	M.Accent(&R, &G, &B);
	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	pG->SetColor(R, G, B, 0.9f);
	HelotyCrossLine(pG, C - vec2(S, 0.0f), C + vec2(S, 0.0f), 1.5f);
	HelotyCrossLine(pG, C - vec2(0.0f, S), C + vec2(0.0f, S), 1.5f);
	pG->QuadsEnd();
}

HELOTY_FEATURE("Crosshair", HCAT_RENDER, 0, 0, HelotyCrosshairWorld)

HELOTY_SETTING_FLOAT("Crosshair", "Distance", &gs_HelotyCrossDist, 40.0f, 200.0f, 20.0f)
HELOTY_SETTING_FLOAT("Crosshair", "Size", &gs_HelotyCrossSize, 3.0f, 12.0f, 1.0f)
