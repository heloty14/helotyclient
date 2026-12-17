// ПАКЕТ: HUD. Интерфейс поверх игры в стиле читов:
//
//  1. ВОТЕРМАРКА (слева сверху): "Heloty Client | 144 fps | 23 ms | 14:05".
//     FPS, пинг и время включаются отдельными настройками.
//  2. BIND LIST (слева под вотермаркой): все функции, у которых есть клавиша:
//     "[V] Freeze Trajectory". Включённые светятся, выключенные тусклые.
//  3. ARRAY LIST (справа сверху): список включённых сейчас функций,
//     самое длинное название сверху.
//
// Все части включаются и выключаются в настройках (ПКМ по кнопке HUD в меню).
// Если вместе включены Coords или FPS Counter, они могут пересекаться с HUD:
// сдвинь HUD настройкой "Offset Y".
#include "../heloty_menu.h"

static bool gs_HelotyHudWatermark = true; // вотермарка
static bool gs_HelotyHudFps = true; // FPS в вотермарке
static bool gs_HelotyHudPing = true; // пинг в вотермарке
static bool gs_HelotyHudTime = false; // время в вотермарке
static bool gs_HelotyHudBinds = true; // список биндов
static bool gs_HelotyHudArray = true; // список включённых функций
static int gs_HelotyHudSize = 8; // размер текста
static int gs_HelotyHudOffsetY = 0; // сдвиг всего HUD вниз
static float gs_HelotyHudFpsSmooth = 60.0f;

static void HelotyHudScreen(CHelotyMenu &M)
{
	float AR, AG, AB;
	M.Accent(&AR, &AG, &AB);

	const float Size = (float)gs_HelotyHudSize;
	const float RowH = Size + 4.0f;
	const float ScreenW = M.ScreenW();
	const std::vector<CHelotyModule> &vModules = M.Modules();

	// сглаженный FPS
	const float Dt = M.FrameTime();
	if(Dt > 0.0f)
		gs_HelotyHudFpsSmooth = gs_HelotyHudFpsSmooth * 0.95f + (1.0f / Dt) * 0.05f;

	float Y = 4.0f + (float)gs_HelotyHudOffsetY;

	// ---------------- 1. вотермарка ----------------
	if(gs_HelotyHudWatermark)
	{
		const std::string Name = "Heloty Client";
		std::string Rest;
		char aBuf[32];
		if(gs_HelotyHudFps)
		{
			str_format(aBuf, sizeof(aBuf), " | %d fps", (int)(gs_HelotyHudFpsSmooth + 0.5f));
			Rest += aBuf;
		}
		if(gs_HelotyHudPing)
		{
			const int Ping = M.Ping();
			if(Ping >= 0)
			{
				str_format(aBuf, sizeof(aBuf), " | %d ms", Ping);
				Rest += aBuf;
			}
		}
		if(gs_HelotyHudTime)
		{
			const time_t Now = time(0);
			const struct tm *pTime = localtime(&Now);
			if(pTime)
			{
				str_format(aBuf, sizeof(aBuf), " | %02d:%02d", pTime->tm_hour, pTime->tm_min);
				Rest += aBuf;
			}
		}

		const float NameW = M.TextW(Name.c_str(), Size);
		const float RestW = M.TextW(Rest.c_str(), Size);
		M.Rect(4.0f, Y, NameW + RestW + 14.0f, RowH, 0.07f, 0.07f, 0.11f, 0.8f);
		M.Rect(4.0f, Y, 2.0f, RowH, AR, AG, AB, 1.0f);
		M.Label(10.0f, Y + 2.0f, Size, Name.c_str(), AR, AG, AB);
		M.Label(10.0f + NameW, Y + 2.0f, Size, Rest.c_str(), 1.0f, 1.0f, 1.0f);
		Y += RowH + 3.0f;
	}

	// ---------------- 2. список биндов ----------------
	if(gs_HelotyHudBinds)
	{
		std::vector<std::string> vLines;
		std::vector<bool> vOn;
		float MaxW = M.TextW("Binds", Size);
		for(size_t i = 0; i < vModules.size(); i++)
		{
			const CHelotyModule &Module = vModules[i];
			if(Module.m_Key <= 0)
				continue;
			const std::string Line = "[" + M.KeyText(Module.m_Key) + "] " + Module.m_Name;
			vLines.push_back(Line);
			vOn.push_back(!Module.m_Button && Module.m_Enabled);
			MaxW = std::max(MaxW, M.TextW(Line.c_str(), Size));
		}

		if(!vLines.empty())
		{
			// заголовок
			M.Rect(4.0f, Y, MaxW + 14.0f, RowH, 0.12f, 0.12f, 0.18f, 0.85f);
			M.Rect(4.0f, Y + RowH - 1.0f, MaxW + 14.0f, 1.0f, AR, AG, AB, 1.0f);
			M.Label(10.0f, Y + 2.0f, Size, "Binds", AR, AG, AB);
			Y += RowH;

			// строки
			for(size_t i = 0; i < vLines.size(); i++)
			{
				M.Rect(4.0f, Y, MaxW + 14.0f, RowH, 0.07f, 0.07f, 0.11f, 0.75f);
				if(vOn[i])
				{
					M.Rect(4.0f, Y, 2.0f, RowH, AR, AG, AB, 1.0f);
					M.Label(10.0f, Y + 2.0f, Size, vLines[i].c_str(), 1.0f, 1.0f, 1.0f);
				}
				else
					M.Label(10.0f, Y + 2.0f, Size, vLines[i].c_str(), 0.55f, 0.55f, 0.65f);
				Y += RowH;
			}
		}
	}

	// ---------------- 3. array list ----------------
	if(gs_HelotyHudArray)
	{
		struct CEntry
		{
			std::string m_Text;
			float m_W;
		};
		std::vector<CEntry> vEntries;
		for(size_t i = 0; i < vModules.size(); i++)
		{
			const CHelotyModule &Module = vModules[i];
			if(!Module.m_Enabled || Module.m_Button || Module.m_Name == "HUD")
				continue;
			CEntry Entry;
			Entry.m_Text = Module.m_Name;
			Entry.m_W = M.TextW(Module.m_Name.c_str(), Size);
			vEntries.push_back(Entry);
		}
		std::sort(vEntries.begin(), vEntries.end(), [](const CEntry &A, const CEntry &B) { return A.m_W > B.m_W; });

		float Y2 = 18.0f + (float)gs_HelotyHudOffsetY; // ниже счётчика FPS в правом верхнем углу
		for(size_t i = 0; i < vEntries.size(); i++)
		{
			const float BlockW = vEntries[i].m_W + 12.0f;
			const float X = ScreenW - 2.0f - BlockW;
			M.Rect(X, Y2, BlockW, RowH, 0.07f, 0.07f, 0.11f, 0.8f);
			M.Rect(ScreenW - 4.0f, Y2, 2.0f, RowH, AR, AG, AB, 1.0f);
			M.Label(X + 4.0f, Y2 + 2.0f, Size, vEntries[i].m_Text.c_str(), AR, AG, AB);
			Y2 += RowH;
		}
	}
}

HELOTY_FEATURE("HUD", HCAT_RENDER, 0, HelotyHudScreen, 0)

// Настройки (окно по ПКМ на кнопке в меню)
HELOTY_SETTING_BOOL("HUD", "Watermark", &gs_HelotyHudWatermark)
HELOTY_SETTING_BOOL("HUD", "FPS", &gs_HelotyHudFps)
HELOTY_SETTING_BOOL("HUD", "Ping", &gs_HelotyHudPing)
HELOTY_SETTING_BOOL("HUD", "Time", &gs_HelotyHudTime)
HELOTY_SETTING_BOOL("HUD", "Bind list", &gs_HelotyHudBinds)
HELOTY_SETTING_BOOL("HUD", "Array list", &gs_HelotyHudArray)
HELOTY_SETTING_INT("HUD", "Size", &gs_HelotyHudSize, 6, 12, 1)
HELOTY_SETTING_INT("HUD", "Offset Y", &gs_HelotyHudOffsetY, 0, 100, 4)
