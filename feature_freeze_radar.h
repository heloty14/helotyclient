// ПАКЕТ: Freeze Radar. Радар заморозки вокруг тии (рисуется в мире).
// Из тии во все стороны "пускаются лучи". Если на луче рядом есть заморозка (freeze),
// в этом месте появляется красный маркер и короткая красная черта от тии в его сторону.
// Чем ближе заморозка, тем ярче и крупнее маркер. Настройки по ПКМ на кнопке в меню.
#include "../heloty_menu.h"

static float gs_HelotyRadarRange = 120.0f; // на каком расстоянии искать заморозку (1 клетка = 32)
static int gs_HelotyRadarRays = 16; // сколько лучей (направлений)
static bool gs_HelotyRadarRing = true; // тонкое кольцо на границе радара

static void HelotyRadarLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

static void HelotyRadarWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();

	const float Pulse = 0.65f + 0.35f * sinf(M.Time() * 6.0f); // мигание

	// кольцо на границе радара
	if(gs_HelotyRadarRing)
	{
		pG->SetColor(1.0f, 0.3f, 0.3f, 0.15f);
		const int Segments = 48;
		vec2 Prev = Pos + vec2(gs_HelotyRadarRange, 0.0f);
		for(int i = 1; i <= Segments; i++)
		{
			const float A = (float)i / (float)Segments * 6.2831853f;
			const vec2 Next = Pos + vec2(cosf(A), sinf(A)) * gs_HelotyRadarRange;
			HelotyRadarLine(pG, Prev, Next, 0.8f);
			Prev = Next;
		}
	}

	// лучи
	for(int i = 0; i < gs_HelotyRadarRays; i++)
	{
		const float A = (float)i / (float)gs_HelotyRadarRays * 6.2831853f;
		const vec2 Dir = vec2(cosf(A), sinf(A));
		for(float d = 16.0f; d <= gs_HelotyRadarRange; d += 8.0f)
		{
			const vec2 P = Pos + Dir * d;
			if(!M.IsFreezeAt(P))
				continue;

			const float Close = 1.0f - d / gs_HelotyRadarRange; // 0 далеко, 1 вплотную
			pG->SetColor(1.0f, 0.45f - 0.3f * Close, 0.15f, (0.35f + 0.6f * Close) * Pulse);
			const float S = 3.0f + 4.0f * Close;
			IGraphics::CQuadItem Marker(P.x - S / 2.0f, P.y - S / 2.0f, S, S);
			pG->QuadsDrawTL(&Marker, 1);
			HelotyRadarLine(pG, Pos + Dir * 20.0f, Pos + Dir * (24.0f + 12.0f * Close), 1.8f);
			break; // на этом луче нашли ближайшую заморозку, дальше не ищем
		}
	}

	pG->QuadsEnd();
}

HELOTY_FEATURE("Freeze Radar", HCAT_MOVEMENT, 0, 0, HelotyRadarWorld)

HELOTY_SETTING_FLOAT("Freeze Radar", "Range", &gs_HelotyRadarRange, 40.0f, 300.0f, 20.0f)
HELOTY_SETTING_INT("Freeze Radar", "Rays", &gs_HelotyRadarRays, 8, 32, 4)
HELOTY_SETTING_BOOL("Freeze Radar", "Ring", &gs_HelotyRadarRing)
