// ПАКЕТ: Motion Blur. За тией тянутся полупрозрачные копии её прошлых позиций (рисуется в мире).
// Копий мало (по умолчанию 3), нагрузка небольшая. Выключи, если нетбук тормозит.
#include "../heloty_menu.h"

static int gs_HelotyBlurCopies = 3; // сколько копий
static float gs_HelotyBlurAlpha = 0.35f; // прозрачность самой дальней копии
static std::vector<vec2> gs_vHelotyBlurPos;

static void HelotyMotionBlurWorld(CHelotyMenu &M)
{
	vec2 Pos;
	if(!M.LocalPos(&Pos))
	{
		gs_vHelotyBlurPos.clear();
		return;
	}

	gs_vHelotyBlurPos.push_back(Pos);
	const size_t Max = (size_t)gs_HelotyBlurCopies + 1;
	while(gs_vHelotyBlurPos.size() > Max)
		gs_vHelotyBlurPos.erase(gs_vHelotyBlurPos.begin());

	float R, G, B;
	M.Accent(&R, &G, &B);
	IGraphics *pG = M.Gfx();
	pG->TextureClear();
	pG->BlendNormal();
	pG->QuadsBegin();
	const size_t N = gs_vHelotyBlurPos.size();
	for(size_t i = 0; i + 1 < N; i++) // последнюю (текущую) позицию не копируем
	{
		const float Strength = (float)(i + 1) / (float)N; // ближе к текущей = заметнее
		pG->SetColor(R, G, B, gs_HelotyBlurAlpha * Strength);
		IGraphics::CQuadItem Copy(gs_vHelotyBlurPos[i].x - 14.0f, gs_vHelotyBlurPos[i].y - 14.0f, 28.0f, 28.0f);
		pG->QuadsDrawTL(&Copy, 1);
	}
	pG->QuadsEnd();
}

HELOTY_FEATURE("Motion Blur", HCAT_RENDER, 0, 0, HelotyMotionBlurWorld)

HELOTY_SETTING_INT("Motion Blur", "Copies", &gs_HelotyBlurCopies, 1, 8, 1)
HELOTY_SETTING_FLOAT("Motion Blur", "Alpha", &gs_HelotyBlurAlpha, 0.1f, 0.8f, 0.1f)
