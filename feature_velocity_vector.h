// ПАКЕТ: Velocity Vector. Стрелка от тии показывает направление и скорость полёта.
// Длина и цвет растут со скоростью. Нужен предсказанный ввод (cl_predict 1, по умолчанию включено).
#include "../heloty_menu.h"

static float gs_HelotyVelScale = 6.0f; // длина стрелки на единицу скорости

static void HelotyVelLine(IGraphics *pG, vec2 A, vec2 B, float Width)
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

static void HelotyVelWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
		return;
	CCharacterCore Core;
	if(!M.PredictCore(&Core))
		return;

	const float Speed = length(Core.m_Vel);
	if(Speed < 0.5f)
		return;

	const vec2 Dir = Core.m_Vel / Speed;
	const vec2 Tip = Pos + Core.m_Vel * gs_HelotyVelScale;
	const vec2 N = vec2(-Dir.y, Dir.x);
	const float T = std::min(Speed / 20.0f, 1.0f);

	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	pG->SetColor(1.0f, 1.0f - 0.6f * T, 0.2f, 0.9f);
	HelotyVelLine(pG, Pos, Tip, 2.0f);
	HelotyVelLine(pG, Tip, Tip - Dir * 8.0f + N * 4.0f, 2.0f);
	HelotyVelLine(pG, Tip, Tip - Dir * 8.0f - N * 4.0f, 2.0f);
	pG->QuadsEnd();
}

HELOTY_FEATURE("Velocity Vector", HCAT_MOVEMENT, 0, 0, HelotyVelWorld)

HELOTY_SETTING_FLOAT("Velocity Vector", "Scale", &gs_HelotyVelScale, 2.0f, 15.0f, 1.0f)
