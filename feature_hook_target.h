// ПАКЕТ: Hook Target. Показывает, во что ты сейчас попадёшь крюком:
// ближайший к прицелу игрок в радиусе хука обводится кольцом (он в приоритете),
// иначе, если впереди стена, которую можно хукать, подсвечивается её точка.
#include "../heloty_menu.h"

static bool gs_HelotyHookTargetTees = true; // подсвечивать игроков

static void HelotyHookTargetLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

static void HelotyHookTargetRing(IGraphics *pG, vec2 C, float Radius, float Width)
{
	const int Segments = 16;
	vec2 Prev = C + vec2(Radius, 0.0f);
	for(int i = 1; i <= Segments; i++)
	{
		const float A = (float)i / (float)Segments * 6.2831853f;
		const vec2 Next = C + vec2(cosf(A), sinf(A)) * Radius;
		HelotyHookTargetLine(pG, Prev, Next, Width);
		Prev = Next;
	}
}

static void HelotyHookTargetWorld(CHelotyMenu &M)
{
	vec2 Start;
	if(!M.LocalPos(&Start))
		return;
	vec2 Aim;
	if(!M.AimVec(&Aim))
		return;

	const vec2 Dir = normalize(Aim);
	const float Range = M.HookLength();
	const vec2 To = Start + Dir * Range;
	vec2 Hit = To;
	vec2 Before = To;
	const int Tile = M.Raycast(Start, To, &Hit, &Before);

	// ближайший к прицелу игрок в радиусе хука
	int Best = -1;
	float BestCos = 0.96f; // примерно 16 градусов от прицела
	vec2 BestPos = To;
	if(gs_HelotyHookTargetTees)
	{
		const int Local = M.LocalId();
		for(int i = 0; i < M.MaxClients(); i++)
		{
			if(i == Local || !M.PlayerExists(i))
				continue;
			vec2 P;
			if(!M.PlayerPos(i, &P))
				continue;
			const vec2 D = P - Start;
			const float Dist = length(D);
			if(Dist < 1.0f || Dist > Range)
				continue;
			const float C = dot(D / Dist, Dir);
			if(C > BestCos)
			{
				BestCos = C;
				Best = i;
				BestPos = P;
			}
		}
	}

	float R, G, B;
	M.Accent(&R, &G, &B);
	const float Pulse = 0.6f + 0.4f * sinf(M.Time() * 8.0f);

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	if(Best >= 0)
	{
		pG->SetColor(R, G, B, Pulse);
		HelotyHookTargetRing(pG, BestPos, 16.0f, 1.6f);
	}
	else if(Tile == 1)
	{
		pG->SetColor(R, G, B, Pulse);
		IGraphics::CQuadItem Mark(Hit.x - 4.0f, Hit.y - 4.0f, 8.0f, 8.0f);
		pG->QuadsDrawTL(&Mark, 1);
	}
	pG->QuadsEnd();
}

HELOTY_FEATURE("Hook Target", HCAT_TEE, 0, 0, HelotyHookTargetWorld)

HELOTY_SETTING_BOOL("Hook Target", "Players", &gs_HelotyHookTargetTees)
