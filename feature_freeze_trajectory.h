// ПАКЕТ: Freeze Trajectory (Avoid Freeze Trajectory).
//
// Рисует в мире:
//  1. ТРАЕКТОРИЮ: куда полетит твоя тия в ближайшие 50 тиков (1 секунда),
//     если продолжишь так же. Точки на линии стоят через каждые 5 тиков (0,1 сек).
//     Если на пути заморозка (freeze), линия краснеет и заканчивается красным крестом.
//  2. ХИТ-МАРКЕР ДЛЯ ХУКА: тонкая линия от тии по прицелу и маркер в том месте, куда
//     хук зацепится:
//        зелёный круг с крестом = можно хукать (стена, в радиусе хука);
//        оранжевый крест        = нехукаемая стена (nohook);
//        серое кольцо           = в радиусе хука ничего нет.
//
// Файл подключается через #include (см. patch.sh), больше нигде ничего менять не нужно.
#include "../heloty_menu.h"

// ---- настройки (можно менять) ----
static int gs_HelotyTrajSteps = 50; // сколько тиков вперёд предсказывать
static int gs_HelotyTrajDotEvery = 5; // точка на траектории через столько тиков
static bool gs_HelotyTrajKeepDir = true; // true: считаем, что ты продолжаешь держать ту же клавишу влево/вправо
static bool gs_HelotyTrajShowPath = true; // показывать траекторию
static bool gs_HelotyTrajShowHook = true; // показывать хит-маркер хука
static const float HELOTY_TRAJ_BODY = 12.0f; // насколько от центра тии проверяем касание заморозки

// Линия толщиной Width от точки A до точки B (рисуется внутри QuadsBegin/QuadsEnd).
static void HelotyTrajLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

// Кольцо из линий.
static void HelotyTrajRing(IGraphics *pG, vec2 C, float Radius, float Width)
{
	const int Segments = 16;
	vec2 Prev = C + vec2(Radius, 0.0f);
	for(int i = 1; i <= Segments; i++)
	{
		const float A = (float)i / (float)Segments * 6.2831853f;
		const vec2 Next = C + vec2(cosf(A), sinf(A)) * Radius;
		HelotyTrajLine(pG, Prev, Next, Width);
		Prev = Next;
	}
}

// Крест (X) из двух линий.
static void HelotyTrajCross(IGraphics *pG, vec2 C, float Size, float Width)
{
	HelotyTrajLine(pG, C + vec2(-Size, -Size), C + vec2(Size, Size), Width);
	HelotyTrajLine(pG, C + vec2(-Size, Size), C + vec2(Size, -Size), Width);
}

// Задевает ли тия заморозку, если стоит в точке P.
static bool HelotyTrajTouchesFreeze(CHelotyMenu &M, vec2 P)
{
	const float R = HELOTY_TRAJ_BODY;
	return M.IsFreezeAt(P) || M.IsFreezeAt(P + vec2(R, 0.0f)) || M.IsFreezeAt(P + vec2(-R, 0.0f)) ||
	       M.IsFreezeAt(P + vec2(0.0f, R)) || M.IsFreezeAt(P + vec2(0.0f, -R));
}

static void HelotyFreezeTrajectoryWorld(CHelotyMenu &M)
{
	vec2 Start;
	if(!M.LocalPos(&Start))
		return;

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();

	// ------------------------------------------------------------------
	// 1. ТРАЕКТОРИЯ
	// ------------------------------------------------------------------
	CCharacterCore Core;
	if(gs_HelotyTrajShowPath && M.PredictCore(&Core))
	{
		if(!gs_HelotyTrajKeepDir)
			Core.m_Direction = 0;

		vec2 Prev = Core.m_Pos;
		bool HitFreeze = false;
		int Still = 0;

		for(int i = 1; i <= gs_HelotyTrajSteps; i++)
		{
			Core.Tick(false);
			Core.Move();

			const vec2 P = Core.m_Pos;
			const bool Hit = HelotyTrajTouchesFreeze(M, P);
			const float T = (float)i / (float)gs_HelotyTrajSteps;

			// цвет линии: зелёный, дальше желтеет и бледнеет; красный, если задела заморозку
			if(Hit)
				pG->SetColor(1.0f, 0.2f, 0.2f, 0.95f);
			else
				pG->SetColor(0.3f + 0.7f * T, 1.0f - 0.25f * T, 0.4f, 0.9f - 0.5f * T);
			HelotyTrajLine(pG, Prev, P, 1.6f);

			// точка через каждые несколько тиков (предсказание шагов)
			if(i % gs_HelotyTrajDotEvery == 0 && !Hit)
			{
				pG->SetColor(1.0f, 1.0f, 1.0f, 0.8f * (1.0f - 0.6f * T));
				IGraphics::CQuadItem Dot(P.x - 1.6f, P.y - 1.6f, 3.2f, 3.2f);
				pG->QuadsDrawTL(&Dot, 1);
			}

			if(distance(Prev, P) < 0.05f)
				Still++;
			else
				Still = 0;
			Prev = P;

			if(Hit)
			{
				HitFreeze = true;
				break;
			}
			if(Still >= 3)
				break; // тия остановилась, дальше считать нечего
		}

		// маркер в конце пути
		if(HitFreeze)
		{
			pG->SetColor(1.0f, 0.15f, 0.15f, 0.95f);
			HelotyTrajCross(pG, Prev, 7.0f, 2.0f);
			HelotyTrajRing(pG, Prev, 11.0f, 1.4f);
		}
		else
		{
			pG->SetColor(1.0f, 1.0f, 1.0f, 0.6f);
			HelotyTrajRing(pG, Prev, 4.0f, 1.2f);
		}
	}

	// ------------------------------------------------------------------
	// 2. ХИТ-МАРКЕР ДЛЯ ХУКА
	// ------------------------------------------------------------------
	vec2 Aim;
	if(gs_HelotyTrajShowHook && M.AimVec(&Aim))
	{
		const vec2 Dir = normalize(Aim);
		const float Range = M.HookLength();
		const vec2 To = Start + Dir * Range;

		vec2 Hit = To;
		vec2 Before = To;
		const int Tile = M.Raycast(Start, To, &Hit, &Before);

		// тонкая линия прицела до места попадания
		pG->SetColor(1.0f, 1.0f, 1.0f, 0.18f);
		HelotyTrajLine(pG, Start, Tile ? Hit : To, 0.8f);

		if(Tile == 1)
		{
			// можно хукать: зелёный круг с крестом
			pG->SetColor(0.2f, 1.0f, 0.4f, 0.95f);
			HelotyTrajRing(pG, Hit, 6.0f, 1.5f);
			HelotyTrajCross(pG, Hit, 3.5f, 1.4f);
		}
		else if(Tile != 0)
		{
			// нехукаемая стена: оранжевый крест
			pG->SetColor(1.0f, 0.6f, 0.1f, 0.95f);
			HelotyTrajCross(pG, Hit, 5.0f, 1.8f);
		}
		else
		{
			// в радиусе хука ничего нет: серое кольцо на конце
			pG->SetColor(0.7f, 0.7f, 0.7f, 0.5f);
			HelotyTrajRing(pG, To, 4.0f, 1.0f);
		}
	}

	pG->QuadsEnd();
}

HELOTY_FEATURE("Freeze Trajectory", HCAT_MOVEMENT, 0, 0, HelotyFreezeTrajectoryWorld)

// Настройки (окно по ПКМ на кнопке в меню)
HELOTY_SETTING_INT("Freeze Trajectory", "Steps", &gs_HelotyTrajSteps, 10, 150, 10)
HELOTY_SETTING_INT("Freeze Trajectory", "Dot every", &gs_HelotyTrajDotEvery, 1, 10, 1)
HELOTY_SETTING_BOOL("Freeze Trajectory", "Keep direction", &gs_HelotyTrajKeepDir)
HELOTY_SETTING_BOOL("Freeze Trajectory", "Show path", &gs_HelotyTrajShowPath)
HELOTY_SETTING_BOOL("Freeze Trajectory", "Hook marker", &gs_HelotyTrajShowHook)
