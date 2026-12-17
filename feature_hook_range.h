// ПАКЕТ: Hook Range. Кольцо вокруг тии радиусом в дальность твоего хука:
// сразу видно, до каких стен можно дотянуться. Настройки по ПКМ на кнопке в меню.
#include "../heloty_menu.h"

static float gs_HelotyHookRangeAlpha = 0.35f; // прозрачность кольца
static float gs_HelotyHookRangeWidth = 1.0f; // толщина линии

static void HelotyHookRangeLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

static void HelotyHookRangeWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;

	const float Radius = M.HookLength();
	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	pG->SetColor(1.0f, 1.0f, 1.0f, gs_HelotyHookRangeAlpha);

	const int Segments = 64;
	vec2 Prev = Pos + vec2(Radius, 0.0f);
	for(int i = 1; i <= Segments; i++)
	{
		const float A = (float)i / (float)Segments * 6.2831853f;
		const vec2 Next = Pos + vec2(cosf(A), sinf(A)) * Radius;
		HelotyHookRangeLine(pG, Prev, Next, gs_HelotyHookRangeWidth);
		Prev = Next;
	}
	pG->QuadsEnd();
}

HELOTY_FEATURE("Hook Range", HCAT_TEE, 0, 0, HelotyHookRangeWorld)

HELOTY_SETTING_FLOAT("Hook Range", "Opacity", &gs_HelotyHookRangeAlpha, 0.1f, 1.0f, 0.1f)
HELOTY_SETTING_FLOAT("Hook Range", "Thickness", &gs_HelotyHookRangeWidth, 0.5f, 3.0f, 0.5f)
