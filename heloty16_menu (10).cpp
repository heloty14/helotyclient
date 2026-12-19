/*
 ============================================================================
  HELOTY CLIENT: КАК ДОБАВИТЬ ФУНКЦИЮ (ПАКЕТ)
 ============================================================================

  Каждая функция это отдельный файл-пакет  feature_<имя>.h  в корне
  репозитория. Сборка САМА подключает все такие файлы через #include
  (смотри patch.sh), ничего больше править не нужно:

      1. Создай файл feature_moja.h (образец: feature_template.txt).
      2. Загрузи его в корень репозитория.
      3. Сборка подключит его, и кнопка появится в меню.

  Нажатие на кнопку в игре подключает пакет (его хуки начинают работать),
  повторное нажатие отключает. Удалил файл, пакет исчез из клиента.

  В файле-пакете пишется функция и одна строка регистрации:

     Переключатель (вкл/выкл), хуки можно не использовать, ставь 0:
         HELOTY_FEATURE("Название", HCAT_RENDER, ToggleFn, ScreenFn, WorldFn)
         ToggleFn(CHelotyMenu &M, bool On)  один раз при клике
         ScreenFn(CHelotyMenu &M)           каждый кадр, поверх экрана
                                            (высота = 300, ширина = M.ScreenW())
         WorldFn(CHelotyMenu &M)            каждый кадр, в мире игры

     Кнопка-действие (как exec): нажал, выполнилось, кнопка выключилась:
         HELOTY_COMMAND("Название", HCAT_MISC, "kill")
         (несколько команд через ;  например "exec my.cfg; echo ok")

  НАСТРОЙКИ ФУНКЦИИ (окно открывается правой кнопкой мыши по кнопке в игре):
         static float gs_Dlina = 70.0f;
         HELOTY_SETTING_FLOAT("Название кнопки", "Длина", &gs_Dlina, 10.0f, 150.0f, 10.0f)
         HELOTY_SETTING_INT("Название кнопки", "Количество", &gs_Kolvo, 1, 50, 1)
         HELOTY_SETTING_BOOL("Название кнопки", "Тень", &gs_Ten)
     В коде функции просто пользуйся переменной (gs_Dlina). ЛКМ по настройке
     увеличивает значение, ПКМ уменьшает. Значения сохраняются в файл.

  БИНДЫ: ПКМ по кнопке, строка Bind, нажми клавишу. Или панель Menu, кнопка
     Binds: окно со списком всех функций (ЛКМ задать клавишу, ПКМ убрать).
     Бинд переключает функцию (или запускает кнопку-действие) прямо в игре.
     Бинды и настройки сохраняются в heloty_settings.cfg.

  Чем пользоваться внутри пакета (объект M):
         M.LocalPos(&Pos)   позиция твоей тии в мире (false, если тии нет)
         M.Gfx()            графика (QuadsBegin, SetColor, QuadsDrawTL ...)
         M.Rect(x,y,w,h,r,g,b,a)   прямоугольник
         M.Label(x,y,размер,"текст",r,g,b)   текст
         M.IsFreezeAt(Pos)  есть ли в точке карты заморозка
         M.Raycast(от, до, &Hit, &Before)   луч до первой стены
         M.PredictCore(&Core)   копия физики тии (Core.Tick(false); Core.Move();)
         M.AimVec(&Aim), M.HookLength()   прицел и дальность хука
         M.Modules()  список всех кнопок меню (Name, m_Enabled, m_Button, m_Key)
         M.KeyText(код), M.Ping(), M.TextW("текст", размер), M.Accent(&r,&g,&b)
         M.Time(), M.FrameTime(), M.ScreenW(), M.Rnd(), M.Exec("команда")

  КАТЕГОРИИ: HCAT_RENDER, HCAT_MOVEMENT, HCAT_TEE, HCAT_MISC, HCAT_MENU

  УПРАВЛЕНИЕ: Right Shift открыть. Esc закрыть. ЛКМ по кнопке нажать,
     ПКМ по кнопке настройки и бинд. ЛКМ по заголовку панели таскать,
     ПКМ по заголовку свернуть/развернуть.

  РАЗРЕШЕНИЕ: размеры считаются от высоты экрана, поэтому меню выглядит
     одинаково на любом разрешении. При смене разрешения панели
     расставляются заново, а если не помещаются, переносятся на новую строку.
     Размер можно поменять кнопкой "Scale" в панели Menu.
 ============================================================================
*/

#include "heloty_menu.h"

#include <algorithm>
#include <math.h>
#include <stdlib.h>
#include <time.h>

#include <base/system.h>
#include <engine/client.h>
#include <engine/console.h>
#include <engine/graphics.h>
#include <engine/keys.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <game/client/gameclient.h>

static const char *gs_apCategoryNames[NUM_HCATS] = {"Render", "Movement", "Tee", "Misc", "Menu"};

static const float PANEL_W = 110.0f;
static const float HEAD_H = 16.0f;
static const float ROW_H = 14.0f;
static const float SCREEN_H = 300.0f;
static const float POP_W = 140.0f; // ширина окна настроек
static const float BINDS_W = 150.0f; // ширина окна биндов
static const float BIND_ROW_H = 12.0f;
static const int DRAG_BINDS = 1000; // "таскаем окно биндов"
static const char *gs_pSaveFile = "heloty_settings.cfg";

// цветовые темы меню
struct CHelotyTheme
{
	const char *m_pName;
	float m_R, m_G, m_B;
};
static const CHelotyTheme gs_aThemes[] = {
	{"Purple", 0.54f, 0.36f, 1.0f},
	{"Red", 0.92f, 0.22f, 0.27f},
	{"Blue", 0.25f, 0.55f, 1.0f},
	{"Green", 0.25f, 0.80f, 0.45f},
	{"Orange", 1.0f, 0.60f, 0.15f},
	{"Pink", 1.0f, 0.40f, 0.70f},
};
static const int NUM_THEMES = 6;
static const float gs_aScales[] = {0.8f, 1.0f, 1.25f, 1.5f};
static const int NUM_SCALES = 4;
static const float gs_aOpacity[] = {0.6f, 0.75f, 0.92f, 1.0f};
static const int NUM_OPACITY = 4;

static bool Inside(vec2 P, float x, float y, float w, float h)
{
	return P.x >= x && P.x < x + w && P.y >= y && P.y < y + h;
}

static bool IsMouseKey(int Key)
{
	return (Key >= KEY_MOUSE_1 && Key <= KEY_MOUSE_9) || Key == KEY_MOUSE_WHEEL_UP || Key == KEY_MOUSE_WHEEL_DOWN;
}

// реестры пакетов-функций и их настроек (заполняются в feature_*.h)
std::vector<CHelotyFeatureDef> &HelotyFeatureRegistry()
{
	static std::vector<CHelotyFeatureDef> s_vRegistry;
	return s_vRegistry;
}

std::vector<CHelotySettingDef> &HelotySettingRegistry()
{
	static std::vector<CHelotySettingDef> s_vRegistry;
	return s_vRegistry;
}

CHelotyMenu::CHelotyMenu()
{
	m_Active = false;
	m_MousePos = vec2(150.0f, 150.0f);
	m_Dragging = -1;
	m_DragOffset = vec2(0.0f, 0.0f);
	m_EscWasDown = false;
	m_Seed = 12345u;

	m_SettingsModule = -1;
	m_SettingsPos = vec2(0.0f, 0.0f);
	m_BindCapture = -1;
	m_ShowBinds = false;
	m_BindsPos = vec2(10.0f, 22.0f);
	m_ToastUntil = 0.0f;

	m_Theme = 0;
	m_ScaleIdx = 1;
	m_OpacityIdx = 2;
	m_Dim = true;
	m_VW = 480.0f;
	m_VH = SCREEN_H;
	m_NeedLayout = true;
	m_LastW = 0;
	m_LastH = 0;
	m_MainTheme = 0;
	m_MainHidden = false;
	for(int i = 0; i < NUM_HCATS; i++)
	{
		m_aPanelPos[i] = vec2(10.0f, 22.0f);
		m_aPanelOpen[i] = true;
	}
}

CHelotyModule &CHelotyMenu::AddModule(const char *pName, int Category)
{
	m_vModules.push_back(CHelotyModule());
	CHelotyModule &Module = m_vModules.back();
	Module.m_Name = pName;
	Module.m_Category = Category;
	return Module;
}

CHelotyModule &CHelotyMenu::AddButton(const char *pName, int Category, std::function<void()> Action)
{
	CHelotyModule &Module = AddModule(pName, Category);
	Module.m_Button = true;
	Module.m_OnToggle = [Action](bool) { Action(); };
	return Module;
}

CHelotyModule &CHelotyMenu::AddCommand(const char *pName, int Category, const char *pConsoleLine)
{
	const std::string Line = pConsoleLine;
	return AddButton(pName, Category, [this, Line]() { Exec(Line.c_str()); });
}

// ============================================================================
//  API ДЛЯ ПАКЕТОВ-ФУНКЦИЙ
// ============================================================================
IGraphics *CHelotyMenu::Gfx() { return Graphics(); }
ITextRender *CHelotyMenu::Txt() { return TextRender(); }
float CHelotyMenu::Time() { return Client()->LocalTime(); }
float CHelotyMenu::FrameTime() { return Client()->RenderFrameTime(); }
float CHelotyMenu::ScreenW() { return SCREEN_H * Graphics()->ScreenAspect(); }
float CHelotyMenu::ScreenH() { return SCREEN_H; }

bool CHelotyMenu::LocalPos(vec2 *pPos)
{
	if(!m_pClient->m_Snap.m_pLocalCharacter || m_pClient->m_Snap.HELOTY_LOCAL_ID < 0)
		return false;
	*pPos = m_pClient->m_aClients[m_pClient->m_Snap.HELOTY_LOCAL_ID].m_RenderPos;
	return true;
}

bool CHelotyMenu::IsFreezeAt(vec2 Pos)
{
	CCollision *pCollision = m_pClient->Collision();
	const int Index = pCollision->GetMapIndex(Pos);
	const int Tile = pCollision->GetTileIndex(Index);
	const int Front = pCollision->GetFTileIndex(Index);
	const int Freeze = 9; // TILE_FREEZE
	const int DeepFreeze = 12; // TILE_DFREEZE
	return Tile == Freeze || Tile == DeepFreeze || Front == Freeze || Front == DeepFreeze;
}

int CHelotyMenu::Raycast(vec2 From, vec2 To, vec2 *pHit, vec2 *pBefore)
{
	return m_pClient->Collision()->IntersectLine(From, To, pHit, pBefore);
}

bool CHelotyMenu::PredictCore(CCharacterCore *pCore)
{
	if(!m_pClient->m_Snap.m_pLocalCharacter || m_pClient->m_Snap.HELOTY_LOCAL_ID < 0)
		return false;
	if(!g_Config.m_ClPredict)
		return false;
	*pCore = m_pClient->m_PredictedChar;
	return true;
}

bool CHelotyMenu::AimVec(vec2 *pAim)
{
	*pAim = m_pClient->m_Controls.m_aMousePos[g_Config.m_ClDummy];
	return length(*pAim) > 0.001f;
}

float CHelotyMenu::HookLength()
{
	const float Length = m_pClient->m_aTuning[g_Config.m_ClDummy].m_HookLength;
	return Length;
}

int CHelotyMenu::Ping()
{
	const int Id = m_pClient->m_Snap.HELOTY_LOCAL_ID;
	if(Id < 0 || !m_pClient->m_Snap.m_apPlayerInfos[Id])
		return -1;
	return m_pClient->m_Snap.m_apPlayerInfos[Id]->m_Latency;
}

float CHelotyMenu::TextW(const char *pText, float Size)
{
	return TextRender()->TextWidth(0, Size, pText, -1, -1.0f);
}

void CHelotyMenu::Accent(float *pR, float *pG, float *pB)
{
	const CHelotyTheme &T = gs_aThemes[m_Theme];
	*pR = T.m_R;
	*pG = T.m_G;
	*pB = T.m_B;
}

int CHelotyMenu::LocalId()
{
	return m_pClient->m_Snap.HELOTY_LOCAL_ID;
}

bool CHelotyMenu::PlayerExists(int Id)
{
	return Id >= 0 && Id < MAX_CLIENTS && m_pClient->m_Snap.m_apPlayerInfos[Id] != 0;
}

bool CHelotyMenu::PlayerPos(int Id, vec2 *pPos)
{
	if(!PlayerExists(Id))
		return false;
	*pPos = m_pClient->m_aClients[Id].m_RenderPos;
	return true;
}

const char *CHelotyMenu::PlayerName(int Id)
{
	if(Id < 0 || Id >= MAX_CLIENTS)
		return "";
	return m_pClient->m_aClients[Id].m_aName;
}

const char *CHelotyMenu::PlayerClan(int Id)
{
	if(Id < 0 || Id >= MAX_CLIENTS)
		return "";
	return m_pClient->m_aClients[Id].m_aClan;
}

int CHelotyMenu::MaxClients()
{
	return MAX_CLIENTS;
}

bool CHelotyMenu::KeyDown(int Key)
{
#ifdef HELOTY_HAS_KEYISPRESSED
	return Input()->KeyIsPressed(Key);
#else
	return false;
#endif
}

bool CHelotyMenu::Connected()
{
	return Client()->State() == IClient::STATE_ONLINE;
}

bool CHelotyMenu::Offline()
{
	return Client()->State() == IClient::STATE_OFFLINE;
}

void CHelotyMenu::SetEnabled(const char *pName, bool On)
{
	for(size_t i = 0; i < m_vModules.size(); i++)
		if(!m_vModules[i].m_Button && m_vModules[i].m_Name == pName)
			m_vModules[i].m_Enabled = On;
}

bool CHelotyMenu::MenuOpen()
{
	return m_Active;
}

vec2 CHelotyMenu::MenuMouse()
{
	return m_MousePos * (SCREEN_H / m_VH);
}

// ============================================================================
//  ГЛАВНОЕ МЕНЮ (стиль референса)
// ============================================================================
struct CHelotyMainTheme
{
	const char *m_pName;
	float m_BgR, m_BgG, m_BgB; // фон
	float m_AccR, m_AccG, m_AccB; // цвет логотипа и кнопок
};
static const CHelotyMainTheme gs_aMainThemes[] = {
	{"Blue", 0.02f, 0.03f, 0.06f, 0.25f, 0.55f, 1.0f},
	{"Purple", 0.03f, 0.02f, 0.06f, 0.62f, 0.38f, 1.0f},
	{"Red", 0.06f, 0.02f, 0.02f, 0.95f, 0.25f, 0.28f},
	{"Green", 0.02f, 0.05f, 0.03f, 0.25f, 0.85f, 0.5f},
	{"Mono", 0.04f, 0.04f, 0.04f, 0.85f, 0.85f, 0.85f},
};
static const int NUM_MAIN_THEMES = 5;
static const int NUM_MAIN_BUTTONS = 6;
static const char *gs_apMainLabels[NUM_MAIN_BUTTONS] = {"Одиночная игра", "Сетевая игра", "Аккаунты", "Настройки", "", "Выйти"};

// Кнопки в координатах экрана высотой 300. Пятая (индекс 4) = смена темы.
static void MainButtonRect(int i, float W, vec2 *pP, float *pH)
{
	*pP = vec2(W - 150.0f, 72.0f + 22.0f * (float)i + (i == 5 ? 10.0f : 0.0f));
	*pH = 17.0f;
}

bool CHelotyMenu::MainMenuActive()
{
	// отключено: оверлей не был нужен, стартовый экран игры меняется в menus_start.cpp
	return false;
}

bool CHelotyMenu::MainMenuClick(vec2 P)
{
	const float W = ScreenW();
	for(int i = 0; i < NUM_MAIN_BUTTONS; i++)
	{
		vec2 B;
		float H;
		MainButtonRect(i, W, &B, &H);
		if(!Inside(P, B.x, B.y, 130.0f, H))
			continue;

		if(i == 4)
			m_MainTheme = (m_MainTheme + 1) % NUM_MAIN_THEMES;
		else if(i == 5)
			Exec("quit");
		else
			m_MainHidden = true; // Одиночная/Сетевая/Аккаунты/Настройки: показываем штатное меню игры
		return true;
	}
	return true; // клик по фону не должен проходить в штатное меню
}

void CHelotyMenu::DrawMainMenu()
{
	const CHelotyMainTheme &T = gs_aMainThemes[m_MainTheme];
	const float W = ScreenW();
	const float H = SCREEN_H;

	Graphics()->MapScreen(0.0f, 0.0f, W, H);
	Graphics()->BlendNormal();

	// фон и мягкое свечение за логотипом
	Rect(0.0f, 0.0f, W, H, T.m_BgR, T.m_BgG, T.m_BgB, 1.0f);
	for(int i = 0; i < 4; i++)
	{
		const float S = 50.0f + 30.0f * (float)i;
		Rect(W * 0.3f - S, H * 0.45f - S, S * 2.0f, S * 2.0f, T.m_AccR, T.m_AccG, T.m_AccB, 0.025f);
	}
	Rect(W - 160.0f, 0.0f, 160.0f, H, 0.0f, 0.0f, 0.0f, 0.25f); // затемнение под колонкой кнопок

	// логотип: текст с ореолом
	const float LogoSize = 56.0f;
	const float LW = TextW("HELOTY", LogoSize);
	const float LX = W * 0.3f - LW / 2.0f;
	const float LY = H * 0.45f - 30.0f;
	TextRender()->TextColor(T.m_AccR, T.m_AccG, T.m_AccB, 0.25f);
	TextRender()->Text(0, LX - 2.0f, LY, LogoSize, "HELOTY", -1);
	TextRender()->Text(0, LX + 2.0f, LY, LogoSize, "HELOTY", -1);
	TextRender()->Text(0, LX, LY - 2.0f, LogoSize, "HELOTY", -1);
	TextRender()->Text(0, LX, LY + 2.0f, LogoSize, "HELOTY", -1);
	TextRender()->TextColor(T.m_AccR, T.m_AccG, T.m_AccB, 1.0f);
	TextRender()->Text(0, LX, LY, LogoSize, "HELOTY", -1);
	const float CW = TextW("CLIENT", 14.0f);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.75f);
	TextRender()->Text(0, W * 0.3f - CW / 2.0f, LY + 58.0f, 14.0f, "CLIENT", -1);

	// название над колонкой кнопок
	const char *pTitle = "Heloty Client";
	TextRender()->TextColor(T.m_AccR, T.m_AccG, T.m_AccB, 1.0f);
	TextRender()->Text(0, W - 150.0f + 65.0f - TextW(pTitle, 10.0f) / 2.0f, 30.0f, 10.0f, pTitle, -1);

	// кнопки
	const vec2 Mouse = MenuMouse();
	for(int i = 0; i < NUM_MAIN_BUTTONS; i++)
	{
		vec2 B;
		float BH;
		MainButtonRect(i, W, &B, &BH);
		const bool Hover = Inside(Mouse, B.x, B.y, 130.0f, BH);

		Rect(B.x, B.y, 130.0f, BH, 0.04f, 0.05f, 0.07f, 0.85f);
		Rect(B.x, B.y, 130.0f, 1.0f, T.m_AccR, T.m_AccG, T.m_AccB, 0.5f);
		Rect(B.x, B.y + BH - 1.0f, 130.0f, 1.0f, T.m_AccR, T.m_AccG, T.m_AccB, 0.5f);
		if(Hover)
			Rect(B.x, B.y, 130.0f, BH, T.m_AccR, T.m_AccG, T.m_AccB, 0.22f);

		char aBuf[48];
		if(i == 4)
			str_format(aBuf, sizeof(aBuf), "Тема: %s", gs_aMainThemes[m_MainTheme].m_pName);
		else
			str_format(aBuf, sizeof(aBuf), "%s", gs_apMainLabels[i]);
		const float TW = TextW(aBuf, 9.0f);
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, Hover ? 1.0f : 0.85f);
		TextRender()->Text(0, B.x + 65.0f - TW / 2.0f, B.y + 4.0f, 9.0f, aBuf, -1);
	}

	const char *pFoot = "Heloty Client  |  DDNet 16.5";
	TextRender()->TextColor(0.5f, 0.5f, 0.6f, 1.0f);
	TextRender()->Text(0, 8.0f, H - 12.0f, 6.0f, pFoot, -1);

	// курсор
	Rect(Mouse.x, Mouse.y, 4.0f, 4.0f, 1.0f, 1.0f, 1.0f, 1.0f);
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}

void CHelotyMenu::Exec(const char *pLine)
{
	m_pClient->Console()->ExecuteLine(pLine);
}

float CHelotyMenu::Rnd()
{
	m_Seed = m_Seed * 1664525u + 1013904223u;
	return (float)(m_Seed >> 8) / 16777216.0f;
}

void CHelotyMenu::Rect(float x, float y, float w, float h, float r, float g, float b, float a)
{
	Graphics()->TextureClear();
	Graphics()->QuadsBegin();
	Graphics()->SetColor(r, g, b, a);
	IGraphics::CQuadItem Item(x, y, w, h);
	Graphics()->QuadsDrawTL(&Item, 1);
	Graphics()->QuadsEnd();
}

void CHelotyMenu::Label(float x, float y, float Size, const char *pText, float r, float g, float b)
{
	TextRender()->TextColor(r, g, b, 1.0f);
	TextRender()->Text(0, x, y, Size, pText, -1);
}

// ============================================================================
//  ПАКЕТЫ-ФУНКЦИИ: patch.sh собирает сюда все feature_*.h через #include
// ============================================================================
#include "heloty_features.inc"

// ============================================================================
//  НАСТРОЙКИ, БИНДЫ, СОХРАНЕНИЕ
// ============================================================================
int CHelotyMenu::FindModule(const std::string &Name)
{
	for(size_t i = 0; i < m_vModules.size(); i++)
		if(m_vModules[i].m_Name == Name)
			return (int)i;
	return -1;
}

std::string CHelotyMenu::KeyLabel(int Key)
{
	if(Key <= 0)
		return "None";
	const char *pName = Input()->KeyName(Key);
	if(!pName || !pName[0])
	{
		char aBuf[16];
		str_format(aBuf, sizeof(aBuf), "Key %d", Key);
		return aBuf;
	}
	std::string Result = pName;
	if(Result.size() > 10)
		Result.resize(10);
	return Result;
}

std::string CHelotyMenu::SettingLabel(const CHelotySetting &Setting)
{
	char aBuf[96];
	if(Setting.m_Type == HELOTY_SET_BOOL)
		str_format(aBuf, sizeof(aBuf), "%s: %s", Setting.m_Name.c_str(), *(bool *)Setting.m_pValue ? "On" : "Off");
	else if(Setting.m_Type == HELOTY_SET_INT)
		str_format(aBuf, sizeof(aBuf), "%s: %d", Setting.m_Name.c_str(), *(int *)Setting.m_pValue);
	else
		str_format(aBuf, sizeof(aBuf), "%s: %.2f", Setting.m_Name.c_str(), *(float *)Setting.m_pValue);
	return aBuf;
}

void CHelotyMenu::SetSettingValue(CHelotySetting &Setting, float Value)
{
	Value = std::max(Setting.m_Min, std::min(Value, Setting.m_Max));
	if(Setting.m_Type == HELOTY_SET_BOOL)
		*(bool *)Setting.m_pValue = Value > 0.5f;
	else if(Setting.m_Type == HELOTY_SET_INT)
		*(int *)Setting.m_pValue = (int)(Value + (Value >= 0.0f ? 0.5f : -0.5f));
	else
		*(float *)Setting.m_pValue = Value;
}

// Dir = +1 увеличить (ЛКМ), -1 уменьшить (ПКМ). После максимума значение прыгает на минимум.
void CHelotyMenu::ChangeSetting(CHelotySetting &Setting, int Dir)
{
	if(Setting.m_Type == HELOTY_SET_BOOL)
	{
		bool *pValue = (bool *)Setting.m_pValue;
		*pValue = !*pValue;
		return;
	}

	float Value = Setting.m_Type == HELOTY_SET_INT ? (float)*(int *)Setting.m_pValue : *(float *)Setting.m_pValue;
	Value += (float)Dir * Setting.m_Step;
	if(Value > Setting.m_Max + 0.0001f)
		Value = Setting.m_Min;
	if(Value < Setting.m_Min - 0.0001f)
		Value = Setting.m_Max;
	SetSettingValue(Setting, Value);
}

void CHelotyMenu::Toast(const std::string &Text)
{
	m_ToastText = Text;
	m_ToastUntil = Client()->LocalTime() + 1.6f;
}

// Нажатие на кнопку (мышью или биндом).
void CHelotyMenu::Activate(int Index)
{
	if(Index < 0 || Index >= (int)m_vModules.size())
		return;
	CHelotyModule &Module = m_vModules[Index];
	if(Module.m_Button)
	{
		// кнопка-действие: сработала один раз и "выключилась"
		Module.m_FlashUntil = Client()->LocalTime() + 0.25f;
		if(Module.m_OnToggle)
			Module.m_OnToggle(true);
		Toast(Module.m_Name);
	}
	else
	{
		Module.m_Enabled = !Module.m_Enabled;
		if(Module.m_OnToggle)
			Module.m_OnToggle(Module.m_Enabled);
		Toast(Module.m_Name + (Module.m_Enabled ? ": ON" : ": OFF"));
	}
}

// Можно ли сейчас реагировать на бинды (не печатаем в чате, не открыто меню и консоль).
bool CHelotyMenu::CanUseBinds()
{
	if(m_pClient->m_Chat.IsActive())
		return false;
	if(m_pClient->m_Menus.IsActive())
		return false;
	if(!m_pClient->m_GameConsole.IsClosed())
		return false;
	return true;
}

void CHelotyMenu::Save()
{
	IOHANDLE File = Storage()->OpenFile(gs_pSaveFile, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
		return;

	char aLine[512];
	str_format(aLine, sizeof(aLine), "ui|theme|%d", m_Theme);
	io_write(File, aLine, str_length(aLine));
	io_write_newline(File);
	str_format(aLine, sizeof(aLine), "ui|scale|%d", m_ScaleIdx);
	io_write(File, aLine, str_length(aLine));
	io_write_newline(File);
	str_format(aLine, sizeof(aLine), "ui|opacity|%d", m_OpacityIdx);
	io_write(File, aLine, str_length(aLine));
	io_write_newline(File);
	str_format(aLine, sizeof(aLine), "ui|dim|%d", m_Dim ? 1 : 0);
	io_write(File, aLine, str_length(aLine));
	io_write_newline(File);

	for(size_t i = 0; i < m_vModules.size(); i++)
	{
		const CHelotyModule &Module = m_vModules[i];
		if(Module.m_Key > 0)
		{
			str_format(aLine, sizeof(aLine), "bind|%s|%d", Module.m_Name.c_str(), Module.m_Key);
			io_write(File, aLine, str_length(aLine));
			io_write_newline(File);
		}
		for(size_t s = 0; s < Module.m_vSettings.size(); s++)
		{
			const CHelotySetting &Setting = Module.m_vSettings[s];
			float Value = 0.0f;
			if(Setting.m_Type == HELOTY_SET_BOOL)
				Value = *(bool *)Setting.m_pValue ? 1.0f : 0.0f;
			else if(Setting.m_Type == HELOTY_SET_INT)
				Value = (float)*(int *)Setting.m_pValue;
			else
				Value = *(float *)Setting.m_pValue;
			str_format(aLine, sizeof(aLine), "set|%s|%s|%.4f", Module.m_Name.c_str(), Setting.m_Name.c_str(), Value);
			io_write(File, aLine, str_length(aLine));
			io_write_newline(File);
		}
	}
	io_close(File);
}

void CHelotyMenu::Load()
{
	IOHANDLE File = Storage()->OpenFile(gs_pSaveFile, IOFLAG_READ, IStorage::TYPE_SAVE);
	if(!File)
		return;

	std::string Data;
	char aBuf[1024];
	unsigned Read;
	while((Read = io_read(File, aBuf, sizeof(aBuf))) > 0)
		Data.append(aBuf, Read);
	io_close(File);

	size_t Pos = 0;
	while(Pos < Data.size())
	{
		size_t End = Data.find('\n', Pos);
		if(End == std::string::npos)
			End = Data.size();
		std::string Line = Data.substr(Pos, End - Pos);
		Pos = End + 1;
		if(!Line.empty() && Line[Line.size() - 1] == '\r')
			Line.erase(Line.size() - 1);

		// режем строку по '|'
		std::vector<std::string> vParts;
		size_t Start = 0;
		for(;;)
		{
			const size_t Bar = Line.find('|', Start);
			if(Bar == std::string::npos)
			{
				vParts.push_back(Line.substr(Start));
				break;
			}
			vParts.push_back(Line.substr(Start, Bar - Start));
			Start = Bar + 1;
		}

		if(vParts.size() == 3 && vParts[0] == "ui")
		{
			const int Value = atoi(vParts[2].c_str());
			if(vParts[1] == "theme" && Value >= 0 && Value < NUM_THEMES)
				m_Theme = Value;
			else if(vParts[1] == "scale" && Value >= 0 && Value < NUM_SCALES)
				m_ScaleIdx = Value;
			else if(vParts[1] == "opacity" && Value >= 0 && Value < NUM_OPACITY)
				m_OpacityIdx = Value;
			else if(vParts[1] == "dim")
				m_Dim = Value != 0;
		}
		else if(vParts.size() == 3 && vParts[0] == "bind")
		{
			const int Index = FindModule(vParts[1]);
			if(Index >= 0)
				m_vModules[Index].m_Key = atoi(vParts[2].c_str());
		}
		else if(vParts.size() == 4 && vParts[0] == "set")
		{
			const int Index = FindModule(vParts[1]);
			if(Index < 0)
				continue;
			std::vector<CHelotySetting> &vSettings = m_vModules[Index].m_vSettings;
			for(size_t s = 0; s < vSettings.size(); s++)
				if(vSettings[s].m_Name == vParts[2])
					SetSettingValue(vSettings[s], (float)atof(vParts[3].c_str()));
		}
	}
	m_NeedLayout = true;
}

// ============================================================================
//  СПИСОК КНОПОК В МЕНЮ
// ============================================================================
void CHelotyMenu::OnInit()
{
	// ---- пакеты-функции (feature_*.h) ----
	const std::vector<CHelotyFeatureDef> &vFeatures = HelotyFeatureRegistry();
	for(size_t i = 0; i < vFeatures.size(); i++)
	{
		const CHelotyFeatureDef Def = vFeatures[i];
		if(Def.m_pCommand)
		{
			AddCommand(Def.m_pName, Def.m_Category, Def.m_pCommand);
			continue;
		}

		CHelotyModule &M = AddModule(Def.m_pName, Def.m_Category);
		if(Def.m_pfnToggle)
		{
			void (*Fn)(CHelotyMenu &, bool) = Def.m_pfnToggle;
			M.m_OnToggle = [this, Fn](bool On) { Fn(*this, On); };
		}
		if(Def.m_pfnScreen)
		{
			void (*Fn)(CHelotyMenu &) = Def.m_pfnScreen;
			M.m_OnScreenRender = [this, Fn]() { Fn(*this); };
		}
		if(Def.m_pfnWorld)
		{
			void (*Fn)(CHelotyMenu &) = Def.m_pfnWorld;
			M.m_OnWorldRender = [this, Fn]() { Fn(*this); };
		}
	}

	// ---- настройки функций (HELOTY_SETTING_* в пакетах) ----
	const std::vector<CHelotySettingDef> &vSettingDefs = HelotySettingRegistry();
	for(size_t i = 0; i < vSettingDefs.size(); i++)
	{
		const int Index = FindModule(vSettingDefs[i].m_pFeature);
		if(Index < 0)
			continue;
		CHelotySetting Setting;
		Setting.m_Name = vSettingDefs[i].m_pName;
		Setting.m_Type = vSettingDefs[i].m_Type;
		Setting.m_pValue = vSettingDefs[i].m_pValue;
		Setting.m_Min = vSettingDefs[i].m_Min;
		Setting.m_Max = vSettingDefs[i].m_Max;
		Setting.m_Step = vSettingDefs[i].m_Step;
		m_vModules[Index].m_vSettings.push_back(Setting);
	}

	// ---- Menu (кастомизация самого меню) ----
	{
		CHelotyModule &M = AddButton("Theme", HCAT_MENU, [this]() {
			m_Theme = (m_Theme + 1) % NUM_THEMES;
			Save();
		});
		M.m_GetLabel = [this]() { return std::string("Theme: ") + gs_aThemes[m_Theme].m_pName; };
	}
	{
		CHelotyModule &M = AddButton("Scale", HCAT_MENU, [this]() {
			m_ScaleIdx = (m_ScaleIdx + 1) % NUM_SCALES;
			m_NeedLayout = true;
			Save();
		});
		M.m_GetLabel = [this]() {
			char aBuf[32];
			str_format(aBuf, sizeof(aBuf), "Scale: %d%%", (int)(gs_aScales[m_ScaleIdx] * 100.0f + 0.5f));
			return std::string(aBuf);
		};
	}
	{
		CHelotyModule &M = AddButton("Opacity", HCAT_MENU, [this]() {
			m_OpacityIdx = (m_OpacityIdx + 1) % NUM_OPACITY;
			Save();
		});
		M.m_GetLabel = [this]() {
			char aBuf[32];
			str_format(aBuf, sizeof(aBuf), "Opacity: %d%%", (int)(gs_aOpacity[m_OpacityIdx] * 100.0f + 0.5f));
			return std::string(aBuf);
		};
	}
	{
		CHelotyModule &M = AddButton("Dim", HCAT_MENU, [this]() {
			m_Dim = !m_Dim;
			Save();
		});
		M.m_GetLabel = [this]() { return std::string("Dim: ") + (m_Dim ? "On" : "Off"); };
	}
	AddButton("Reset panels", HCAT_MENU, [this]() { m_NeedLayout = true; });
	{
		// окно со списком всех функций и их клавишами
		CHelotyModule &M = AddButton("Binds", HCAT_MENU, [this]() {
			m_ShowBinds = !m_ShowBinds;
			m_BindCapture = -1;
			if(m_ShowBinds)
				m_BindsPos = vec2(std::max(10.0f, m_VW - BINDS_W - 10.0f), 22.0f);
		});
		M.m_GetLabel = [this]() { return std::string(m_ShowBinds ? "Binds: Close" : "Binds: Open"); };
	}

	// ---- загружаем сохранённые бинды и настройки ----
	Load();
}

// ============================================================================
//  РАСКЛАДКА И ВВОД (обычно трогать не нужно)
// ============================================================================

// Размер "виртуального экрана" меню. Считается от высоты окна, поэтому
// на любом разрешении меню выглядит одинаково. При смене разрешения
// панели расставляются заново.
void CHelotyMenu::UpdateView()
{
	m_VH = SCREEN_H / gs_aScales[m_ScaleIdx];
	m_VW = m_VH * Graphics()->ScreenAspect();

	const int W = Graphics()->ScreenWidth();
	const int H = Graphics()->ScreenHeight();
	if(W != m_LastW || H != m_LastH)
	{
		m_LastW = W;
		m_LastH = H;
		m_NeedLayout = true;
	}
}

float CHelotyMenu::PanelHeight(int Category)
{
	int Count = 0;
	for(size_t i = 0; i < m_vModules.size(); i++)
		if(m_vModules[i].m_Category == Category)
			Count++;
	return HEAD_H + (float)std::max(1, Count) * ROW_H;
}

// высота окна настроек: заголовок, строка Bind, настройки, подсказка
float CHelotyMenu::PopupHeight(const CHelotyModule &Module)
{
	return HEAD_H + ROW_H * (float)(1 + Module.m_vSettings.size()) + 10.0f;
}

float CHelotyMenu::BindsHeight()
{
	return HEAD_H + BIND_ROW_H * (float)std::max<size_t>(1, m_vModules.size()) + 10.0f;
}

// Расставляет панели в ряд, если не помещаются, переносит на следующую строку.
void CHelotyMenu::LayoutPanels()
{
	float x = 10.0f;
	float y = 22.0f;
	float RowMax = 0.0f;
	for(int c = 0; c < NUM_HCATS; c++)
	{
		if(x + PANEL_W > m_VW - 6.0f && x > 10.0f)
		{
			x = 10.0f;
			y += RowMax + 8.0f;
			RowMax = 0.0f;
		}
		m_aPanelPos[c] = vec2(x, y);
		x += PANEL_W + 8.0f;
		RowMax = std::max(RowMax, PanelHeight(c));
	}
	m_NeedLayout = false;
}

bool CHelotyMenu::HandleMove(float x, float y)
{
	if(!m_Active && !MainMenuActive())
		return false;

	UpdateView();
	const float Scale = m_VH / (float)Graphics()->ScreenHeight();
	m_MousePos += vec2(x, y) * Scale;
	m_MousePos.x = std::max(0.0f, std::min(m_MousePos.x, m_VW));
	m_MousePos.y = std::max(0.0f, std::min(m_MousePos.y, m_VH));
	return true;
}

#if defined(HELOTY_CURSOR_NEW)
bool CHelotyMenu::OnCursorMove(float x, float y, IInput::ECursorType CursorType)
{
	return HandleMove(x, y);
}
#elif defined(HELOTY_CURSOR_OLD)
bool CHelotyMenu::OnMouseMove(float x, float y)
{
	return HandleMove(x, y);
}
#endif

bool CHelotyMenu::OnInput(IInput::CEvent Event)
{
	const bool Pressed = (Event.m_Flags & IInput::FLAG_PRESS) != 0;

	if(MainMenuActive())
	{
		if(Pressed && Event.m_Key == KEY_MOUSE_1)
			return MainMenuClick(MenuMouse());
		return false; // остальные клавиши (Esc и т.п.) идут штатному меню
	}

	// ждём клавишу для бинда
	if(m_Active && m_BindCapture >= 0 && Pressed)
	{
		if(Event.m_Key == KEY_ESCAPE || IsMouseKey(Event.m_Key))
		{
			m_BindCapture = -1; // отмена
			return true;
		}
		if(Event.m_Key == KEY_RSHIFT)
			return true; // эта клавиша открывает меню, её занять нельзя

		// одну клавишу можно повесить только на одну функцию
		for(size_t i = 0; i < m_vModules.size(); i++)
			if(m_vModules[i].m_Key == Event.m_Key)
				m_vModules[i].m_Key = 0;
		if(m_BindCapture < (int)m_vModules.size())
		{
			m_vModules[m_BindCapture].m_Key = Event.m_Key;
			Toast(m_vModules[m_BindCapture].m_Name + ": " + KeyLabel(Event.m_Key));
		}
		m_BindCapture = -1;
		Save();
		return true;
	}

	if(Pressed && Event.m_Key == KEY_RSHIFT)
	{
		m_Active = !m_Active;
		m_Dragging = -1;
		m_BindCapture = -1;
		m_SettingsModule = -1;
		return true;
	}

	if(!m_Active)
	{
		// бинды: нажатие нужной клавиши включает или выключает функцию
		if(Pressed && Event.m_Key > 0 && !IsMouseKey(Event.m_Key) && CanUseBinds())
		{
			for(size_t i = 0; i < m_vModules.size(); i++)
			{
				if(m_vModules[i].m_Key == Event.m_Key)
				{
					Activate((int)i);
					return true;
				}
			}
		}
		return false;
	}

	if((Event.m_Flags & IInput::FLAG_RELEASE) && Event.m_Key == KEY_MOUSE_1)
		m_Dragging = -1;

	if(Pressed)
	{
		if(Event.m_Key == KEY_ESCAPE)
		{
			// Esc закрывает сначала окна настроек и биндов, потом само меню
			if(m_SettingsModule >= 0)
				m_SettingsModule = -1;
			else if(m_ShowBinds)
				m_ShowBinds = false;
			else
				m_Active = false;
			m_Dragging = -1;
			return true;
		}

		if(Event.m_Key == KEY_MOUSE_1 || Event.m_Key == KEY_MOUSE_2)
		{
			const bool Left = Event.m_Key == KEY_MOUSE_1;

			// 1) окно настроек (оно сверху всего)
			if(m_SettingsModule >= 0 && m_SettingsModule < (int)m_vModules.size())
			{
				CHelotyModule &Module = m_vModules[m_SettingsModule];
				const vec2 P = m_SettingsPos;
				if(Inside(m_MousePos, P.x, P.y, POP_W, PopupHeight(Module)))
				{
					const int Row = (int)((m_MousePos.y - (P.y + HEAD_H)) / ROW_H);
					if(Row == 0)
					{
						if(Left)
							m_BindCapture = m_SettingsModule; // ждём клавишу
						else
						{
							Module.m_Key = 0; // ПКМ убирает бинд
							Save();
						}
					}
					else if(Row >= 1 && Row - 1 < (int)Module.m_vSettings.size())
					{
						ChangeSetting(Module.m_vSettings[Row - 1], Left ? 1 : -1);
						Save();
					}
					return true;
				}
				// клик мимо окна закрывает его
				m_SettingsModule = -1;
				m_BindCapture = -1;
				return true;
			}

			// 2) окно биндов
			if(m_ShowBinds)
			{
				const vec2 P = m_BindsPos;
				if(Inside(m_MousePos, P.x, P.y, BINDS_W, BindsHeight()))
				{
					if(m_MousePos.y < P.y + HEAD_H)
					{
						if(Left)
						{
							m_Dragging = DRAG_BINDS;
							m_DragOffset = m_MousePos - P;
						}
						else
							m_ShowBinds = false; // ПКМ по заголовку закрывает окно
					}
					else
					{
						const int Row = (int)((m_MousePos.y - (P.y + HEAD_H)) / BIND_ROW_H);
						if(Row >= 0 && Row < (int)m_vModules.size())
						{
							if(Left)
								m_BindCapture = Row;
							else
							{
								m_vModules[Row].m_Key = 0;
								Save();
							}
						}
					}
					return true;
				}
			}

			// 3) обычные панели
			for(int c = 0; c < NUM_HCATS; c++)
			{
				const vec2 P = m_aPanelPos[c];
				if(Inside(m_MousePos, P.x, P.y, PANEL_W, HEAD_H))
				{
					if(Left)
					{
						m_Dragging = c;
						m_DragOffset = m_MousePos - P;
					}
					else
						m_aPanelOpen[c] = !m_aPanelOpen[c];
					return true;
				}

				if(!m_aPanelOpen[c])
					continue;

				float Y = P.y + HEAD_H;
				for(size_t i = 0; i < m_vModules.size(); i++)
				{
					if(m_vModules[i].m_Category != c)
						continue;
					if(Inside(m_MousePos, P.x, Y, PANEL_W, ROW_H))
					{
						if(Left)
							Activate((int)i);
						else
						{
							// ПКМ: окно настроек и бинда этой функции
							m_SettingsModule = (int)i;
							m_SettingsPos = m_MousePos;
							m_BindCapture = -1;
						}
						return true;
					}
					Y += ROW_H;
				}
			}
		}
	}
	return true; // пока меню открыто, ввод в игру не уходит
}

void CHelotyMenu::OnRender()
{
	UpdateView();
	if(m_NeedLayout)
		LayoutPanels();

#ifdef HELOTY_HAS_KEYISPRESSED
	// запасной способ закрыть меню по Esc, если нажатие дошло не до нас
	const bool EscDown = Input()->KeyIsPressed(KEY_ESCAPE);
	if(m_Active && EscDown && !m_EscWasDown && m_BindCapture < 0 && m_SettingsModule < 0 && !m_ShowBinds)
	{
		m_Active = false;
		m_Dragging = -1;
	}
	m_EscWasDown = EscDown;
#endif

	// экранные функции (погода и т.п.) работают, даже когда меню закрыто
	const float Now = Client()->LocalTime();
	bool Mapped = false;
	for(size_t i = 0; i < m_vModules.size(); i++)
	{
		if(m_vModules[i].m_Enabled && m_vModules[i].m_OnScreenRender)
		{
			if(!Mapped)
			{
				Graphics()->MapScreen(0.0f, 0.0f, SCREEN_H * Graphics()->ScreenAspect(), SCREEN_H);
				Graphics()->BlendNormal();
				Mapped = true;
			}
			m_vModules[i].m_OnScreenRender();
		}
	}

	// всплывающее сообщение внизу экрана ("Название: ON")
	if(Now < m_ToastUntil && !m_Active)
	{
		if(!Mapped)
		{
			Graphics()->MapScreen(0.0f, 0.0f, SCREEN_H * Graphics()->ScreenAspect(), SCREEN_H);
			Graphics()->BlendNormal();
			Mapped = true;
		}
		const float Width = SCREEN_H * Graphics()->ScreenAspect();
		const float TextW = (float)m_ToastText.size() * 4.4f;
		const CHelotyTheme &T = gs_aThemes[m_Theme];
		Rect(Width / 2.0f - TextW / 2.0f - 6.0f, SCREEN_H - 40.0f, TextW + 12.0f, 14.0f, 0.07f, 0.07f, 0.11f, 0.85f);
		Rect(Width / 2.0f - TextW / 2.0f - 6.0f, SCREEN_H - 40.0f, 2.5f, 14.0f, T.m_R, T.m_G, T.m_B, 1.0f);
		Label(Width / 2.0f - TextW / 2.0f, SCREEN_H - 38.0f, 9.0f, m_ToastText.c_str(), 1.0f, 1.0f, 1.0f);
	}

	if(Mapped)
		TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);

	if(MainMenuActive())
		DrawMainMenu();
	else if(m_Active)
		DrawMenu();
}

void CHelotyMenu::RenderWorld()
{
	for(size_t i = 0; i < m_vModules.size(); i++)
		if(m_vModules[i].m_Enabled && m_vModules[i].m_OnWorldRender)
			m_vModules[i].m_OnWorldRender();
}

void CHelotyWorld::OnRender()
{
	m_pClient->m_HelotyMenu.RenderWorld();
}

void CHelotyMenu::DrawMenu()
{
	const CHelotyTheme &T = gs_aThemes[m_Theme];
	const float Op = gs_aOpacity[m_OpacityIdx];
	const float Now = Client()->LocalTime();
	const float TopH = 18.0f;

	Graphics()->MapScreen(0.0f, 0.0f, m_VW, m_VH);
	Graphics()->BlendNormal();

	if(m_Dim)
		Rect(0.0f, 0.0f, m_VW, m_VH, 0.0f, 0.0f, 0.0f, 0.45f);

	// верхняя полоса: логотип и подсказка
	Rect(0.0f, 0.0f, m_VW, TopH, 0.04f, 0.04f, 0.07f, 0.92f);
	Rect(0.0f, TopH - 1.0f, m_VW, 1.0f, T.m_R, T.m_G, T.m_B, 1.0f);
	Label(8.0f, 4.0f, 10.0f, "HELOTY", T.m_R, T.m_G, T.m_B);
	Label(8.0f + TextW("HELOTY", 10.0f) + 4.0f, 5.5f, 8.0f, "CLIENT", 1.0f, 1.0f, 1.0f);
	const char *pHint = "RMB settings  |  Esc close";
	Label(m_VW - TextW(pHint, 6.5f) - 8.0f, 6.0f, 6.5f, pHint, 0.5f, 0.5f, 0.6f);

	if(m_Dragging == DRAG_BINDS)
		m_BindsPos = m_MousePos - m_DragOffset;
	else if(m_Dragging >= 0 && m_Dragging < NUM_HCATS)
		m_aPanelPos[m_Dragging] = m_MousePos - m_DragOffset;

	// ---- панели категорий ----
	for(int c = 0; c < NUM_HCATS; c++)
	{
		m_aPanelPos[c].x = std::max(0.0f, std::min(m_aPanelPos[c].x, m_VW - PANEL_W));
		m_aPanelPos[c].y = std::max(TopH, std::min(m_aPanelPos[c].y, m_VH - HEAD_H));
		const vec2 P = m_aPanelPos[c];
		const float H = m_aPanelOpen[c] ? PanelHeight(c) : HEAD_H;

		// тень, тело, шапка с цветной полоской
		Rect(P.x + 2.0f, P.y + 2.0f, PANEL_W, H, 0.0f, 0.0f, 0.0f, 0.35f);
		Rect(P.x, P.y, PANEL_W, H, 0.06f, 0.06f, 0.09f, Op);
		Rect(P.x, P.y, PANEL_W, HEAD_H, 0.11f, 0.11f, 0.17f, Op);
		Rect(P.x, P.y + HEAD_H - 1.0f, PANEL_W, 1.0f, T.m_R, T.m_G, T.m_B, 0.9f);
		Label(P.x + 7.0f, P.y + 4.0f, 8.5f, gs_apCategoryNames[c], 1.0f, 1.0f, 1.0f);
		Label(P.x + PANEL_W - 10.0f, P.y + 3.5f, 9.0f, m_aPanelOpen[c] ? "-" : "+", T.m_R, T.m_G, T.m_B);

		if(!m_aPanelOpen[c])
			continue;

		float Y = P.y + HEAD_H;
		int Count = 0;
		for(size_t i = 0; i < m_vModules.size(); i++)
		{
			const CHelotyModule &Module = m_vModules[i];
			if(Module.m_Category != c)
				continue;
			Count++;

			const bool On = Module.m_Button ? (Module.m_FlashUntil > Now) : Module.m_Enabled;
			const bool Hover = m_SettingsModule < 0 && Inside(m_MousePos, P.x, Y, PANEL_W, ROW_H);

			if(Hover)
				Rect(P.x, Y, PANEL_W, ROW_H, 1.0f, 1.0f, 1.0f, 0.06f);
			if(On)
				Rect(P.x, Y + 2.0f, 2.0f, ROW_H - 4.0f, T.m_R, T.m_G, T.m_B, 1.0f);
			Rect(P.x + 6.0f, Y + ROW_H - 1.0f, PANEL_W - 12.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.04f);

			const std::string Text = Module.m_GetLabel ? Module.m_GetLabel() : Module.m_Name;
			if(On)
				Label(P.x + 8.0f, Y + 3.0f, 8.0f, Text.c_str(), 1.0f, 1.0f, 1.0f);
			else
				Label(P.x + 8.0f, Y + 3.0f, 8.0f, Text.c_str(), 0.5f, 0.5f, 0.6f);

			// клавиша бинда мелко у правого края (левее индикатора)
			if(Module.m_Key > 0)
			{
				const std::string Key = KeyLabel(Module.m_Key);
				const float KW = TextW(Key.c_str(), 6.0f);
				Label(P.x + PANEL_W - 16.0f - KW, Y + 4.5f, 6.0f, Key.c_str(), T.m_R, T.m_G, T.m_B);
			}

			// индикатор: квадрат (заполнен, если включено); для кнопок-действий не нужен
			if(!Module.m_Button)
			{
				const float IX = P.x + PANEL_W - 9.0f;
				const float IY = Y + ROW_H / 2.0f - 2.5f;
				if(On)
					Rect(IX, IY, 5.0f, 5.0f, T.m_R, T.m_G, T.m_B, 1.0f);
				else
				{
					Rect(IX, IY, 5.0f, 1.0f, 0.5f, 0.5f, 0.6f, 0.8f);
					Rect(IX, IY + 4.0f, 5.0f, 1.0f, 0.5f, 0.5f, 0.6f, 0.8f);
					Rect(IX, IY, 1.0f, 5.0f, 0.5f, 0.5f, 0.6f, 0.8f);
					Rect(IX + 4.0f, IY, 1.0f, 5.0f, 0.5f, 0.5f, 0.6f, 0.8f);
				}
			}
			Y += ROW_H;
		}

		if(Count == 0)
		{
			Rect(P.x, Y, PANEL_W, ROW_H, 1.0f, 1.0f, 1.0f, 0.02f);
			Label(P.x + 8.0f, Y + 3.0f, 8.0f, "Empty", 0.5f, 0.5f, 0.6f);
		}
	}

	// ---- окно биндов ----
	if(m_ShowBinds)
	{
		const float H = BindsHeight();
		m_BindsPos.x = std::max(0.0f, std::min(m_BindsPos.x, m_VW - BINDS_W));
		m_BindsPos.y = std::max(TopH, std::min(m_BindsPos.y, m_VH - H));
		const vec2 P = m_BindsPos;

		Rect(P.x + 2.0f, P.y + 2.0f, BINDS_W, H, 0.0f, 0.0f, 0.0f, 0.4f);
		Rect(P.x, P.y, BINDS_W, H, 0.07f, 0.07f, 0.11f, 0.97f);
		Rect(P.x, P.y, BINDS_W, HEAD_H, 0.11f, 0.11f, 0.17f, 1.0f);
		Rect(P.x, P.y + HEAD_H - 1.0f, BINDS_W, 1.0f, T.m_R, T.m_G, T.m_B, 1.0f);
		Label(P.x + 7.0f, P.y + 4.0f, 8.5f, "Binds", 1.0f, 1.0f, 1.0f);

		float Y = P.y + HEAD_H;
		for(size_t i = 0; i < m_vModules.size(); i++)
		{
			const CHelotyModule &Module = m_vModules[i];
			const bool Capturing = m_BindCapture == (int)i;
			if(Capturing)
				Rect(P.x, Y, BINDS_W, BIND_ROW_H, T.m_R, T.m_G, T.m_B, 0.25f);
			else if(m_SettingsModule < 0 && Inside(m_MousePos, P.x, Y, BINDS_W, BIND_ROW_H))
				Rect(P.x, Y, BINDS_W, BIND_ROW_H, 1.0f, 1.0f, 1.0f, 0.06f);

			Label(P.x + 7.0f, Y + 2.0f, 7.0f, Module.m_Name.c_str(), 0.85f, 0.85f, 0.9f);
			const std::string Key = Capturing ? std::string("press key...") : KeyLabel(Module.m_Key);
			Label(P.x + BINDS_W - 7.0f - TextW(Key.c_str(), 7.0f), Y + 2.0f, 7.0f, Key.c_str(), T.m_R, T.m_G, T.m_B);
			Y += BIND_ROW_H;
		}
		Label(P.x + 7.0f, P.y + H - 9.0f, 6.0f, "LMB set key, RMB clear, Esc cancel", 0.5f, 0.5f, 0.6f);
	}

	// ---- окно настроек функции (ПКМ) ----
	if(m_SettingsModule >= 0 && m_SettingsModule < (int)m_vModules.size())
	{
		CHelotyModule &Module = m_vModules[m_SettingsModule];
		const float H = PopupHeight(Module);
		m_SettingsPos.x = std::max(0.0f, std::min(m_SettingsPos.x, m_VW - POP_W));
		m_SettingsPos.y = std::max(TopH, std::min(m_SettingsPos.y, m_VH - H));
		const vec2 P = m_SettingsPos;

		Rect(P.x + 2.0f, P.y + 2.0f, POP_W, H, 0.0f, 0.0f, 0.0f, 0.4f);
		Rect(P.x, P.y, POP_W, H, 0.07f, 0.07f, 0.11f, 0.97f);
		Rect(P.x, P.y, POP_W, HEAD_H, 0.11f, 0.11f, 0.17f, 1.0f);
		Rect(P.x, P.y + HEAD_H - 1.0f, POP_W, 1.0f, T.m_R, T.m_G, T.m_B, 1.0f);
		Label(P.x + 7.0f, P.y + 4.0f, 8.0f, (Module.m_Name + " settings").c_str(), 1.0f, 1.0f, 1.0f);

		float Y = P.y + HEAD_H;

		// строка Bind
		const bool Capturing = m_BindCapture == m_SettingsModule;
		if(Capturing)
			Rect(P.x, Y, POP_W, ROW_H, T.m_R, T.m_G, T.m_B, 0.25f);
		else if(Inside(m_MousePos, P.x, Y, POP_W, ROW_H))
			Rect(P.x, Y, POP_W, ROW_H, 1.0f, 1.0f, 1.0f, 0.06f);
		const std::string BindText = Capturing ? std::string("Bind: press a key...") : std::string("Bind: ") + KeyLabel(Module.m_Key);
		Label(P.x + 7.0f, Y + 3.0f, 8.0f, BindText.c_str(), 1.0f, 1.0f, 1.0f);
		Y += ROW_H;

		// настройки функции
		for(size_t s = 0; s < Module.m_vSettings.size(); s++)
		{
			if(Inside(m_MousePos, P.x, Y, POP_W, ROW_H))
				Rect(P.x, Y, POP_W, ROW_H, 1.0f, 1.0f, 1.0f, 0.06f);
			Rect(P.x + 6.0f, Y + ROW_H - 1.0f, POP_W - 12.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.04f);
			const std::string Text = SettingLabel(Module.m_vSettings[s]);
			Label(P.x + 7.0f, Y + 3.0f, 8.0f, Text.c_str(), 0.85f, 0.85f, 0.9f);
			Y += ROW_H;
		}
		if(Module.m_vSettings.empty())
			Label(P.x + 7.0f, Y + 2.0f, 6.0f, "(no settings for this function)", 0.5f, 0.5f, 0.6f);
		else
			Label(P.x + 7.0f, Y + 2.0f, 6.0f, "LMB +   RMB -   (bind: RMB clears)", 0.5f, 0.5f, 0.6f);
	}

	// ---- курсор: белая точка с акцентной рамкой ----
	const float Cur = 4.0f * (m_VH / SCREEN_H);
	Rect(m_MousePos.x - 1.0f, m_MousePos.y - 1.0f, Cur + 2.0f, Cur + 2.0f, T.m_R, T.m_G, T.m_B, 0.9f);
	Rect(m_MousePos.x, m_MousePos.y, Cur, Cur, 1.0f, 1.0f, 1.0f, 1.0f);

	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
}
