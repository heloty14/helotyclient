// ПАКЕТ: Optimization (на всю игру). Одна кнопка снижает нагрузку на нетбуке:
//  1. выключает тяжёлые визуалы меню: Tile Grid, Freeze Zones, Motion Blur, Mouse Trail,
//     Name Tags, Snow, Rain, Night Tint;
//  2. выключает вертикальную синхронизацию игры (gfx_vsync 0), кадры не ждут монитор.
// Выключил кнопку: визуалы, которые были включены, возвращаются, vsync снова включается.
#include "../heloty_menu.h"

static std::vector<std::string> gs_vHelotyOptSaved;
static const char *gs_apHelotyOptHeavy[] = {"Tile Grid", "Freeze Zones", "Motion Blur", "Mouse Trail", "Name Tags", "Snow", "Rain", "Night Tint"};

static void HelotyOptToggle(CHelotyMenu &M, bool On)
{
	const size_t Count = sizeof(gs_apHelotyOptHeavy) / sizeof(gs_apHelotyOptHeavy[0]);
	if(On)
	{
		gs_vHelotyOptSaved.clear();
		const std::vector<CHelotyModule> &vModules = M.Modules();
		for(size_t i = 0; i < vModules.size(); i++)
		{
			if(!vModules[i].m_Enabled || vModules[i].m_Button)
				continue;
			for(size_t h = 0; h < Count; h++)
			{
				if(vModules[i].m_Name == gs_apHelotyOptHeavy[h])
				{
					gs_vHelotyOptSaved.push_back(vModules[i].m_Name);
					M.SetEnabled(vModules[i].m_Name.c_str(), false);
				}
			}
		}
		M.Exec("gfx_vsync 0");
	}
	else
	{
		for(size_t i = 0; i < gs_vHelotyOptSaved.size(); i++)
			M.SetEnabled(gs_vHelotyOptSaved[i].c_str(), true);
		gs_vHelotyOptSaved.clear();
		M.Exec("gfx_vsync 1");
	}
}

HELOTY_FEATURE("Optimization", HCAT_MISC, HelotyOptToggle, 0, 0)
