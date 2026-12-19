#ifndef GAME_CLIENT_COMPONENTS_HELOTY_MENU_H
#define GAME_CLIENT_COMPONENTS_HELOTY_MENU_H

#include <base/vmath.h>
#include <engine/input.h>
#include <game/client/component.h>

// heloty_cfg.h создаёт patch.sh во время сборки: он смотрит, какие методы есть в этой версии DDNet
#include "heloty_cfg.h"

#include <functional>
#include <string>
#include <vector>

// Категории (панели) меню. Хочешь новую панель: добавь сюда имя,
// потом добавь название в gs_apCategoryNames в heloty_menu.cpp.
enum
{
	HCAT_RENDER = 0,
	HCAT_MOVEMENT,
	HCAT_TEE,
	HCAT_MISC,
	HCAT_MENU,
	NUM_HCATS
};

class CHelotyMenu;
class CCharacterCore;

// Типы настроек функции.
enum
{
	HELOTY_SET_BOOL = 0,
	HELOTY_SET_INT,
	HELOTY_SET_FLOAT
};

// ============================================================================
//  ПАКЕТЫ-ФУНКЦИИ
//  Каждая функция лежит в своём файле feature_<имя>.h в корне репозитория.
//  Сборка подключает такие файлы через #include (см. patch.sh), а кнопка в
//  меню включает и выключает пакет прямо в игре.
// ============================================================================
struct CHelotyFeatureDef
{
	const char *m_pName; // название кнопки
	int m_Category; // панель
	void (*m_pfnToggle)(CHelotyMenu &, bool); // при клике (или 0)
	void (*m_pfnScreen)(CHelotyMenu &); // каждый кадр поверх экрана (или 0)
	void (*m_pfnWorld)(CHelotyMenu &); // каждый кадр в мире игры (или 0)
	const char *m_pCommand; // консольная команда для кнопки-действия (или 0)
};

std::vector<CHelotyFeatureDef> &HelotyFeatureRegistry();

struct CHelotyFeatureRegistrar
{
	CHelotyFeatureRegistrar(const CHelotyFeatureDef &Def) { HelotyFeatureRegistry().push_back(Def); }
};

// Настройка функции (появляется в окне настроек по ПКМ на кнопке).
struct CHelotySettingDef
{
	const char *m_pFeature; // название кнопки-функции, к которой относится
	const char *m_pName; // название настройки
	int m_Type; // HELOTY_SET_BOOL / INT / FLOAT
	void *m_pValue; // указатель на переменную (bool*, int* или float*)
	float m_Min, m_Max, m_Step;
};

std::vector<CHelotySettingDef> &HelotySettingRegistry();

struct CHelotySettingRegistrar
{
	CHelotySettingRegistrar(const CHelotySettingDef &Def) { HelotySettingRegistry().push_back(Def); }
};

#define HELOTY_JOIN2(a, b) a##b
#define HELOTY_JOIN(a, b) HELOTY_JOIN2(a, b)

// Регистрирует переключатель. Ненужные хуки пиши как 0.
//   HELOTY_FEATURE("Название", HCAT_RENDER, ToggleFn, ScreenFn, WorldFn)
#define HELOTY_FEATURE(Name, Category, ToggleFn, ScreenFn, WorldFn) \
	static CHelotyFeatureRegistrar HELOTY_JOIN(g_HelotyFeature, __COUNTER__)(CHelotyFeatureDef{Name, Category, ToggleFn, ScreenFn, WorldFn, 0});

// Регистрирует кнопку-действие, которая выполняет консольную команду (как exec).
//   HELOTY_COMMAND("Название", HCAT_MISC, "kill")
#define HELOTY_COMMAND(Name, Category, Command) \
	static CHelotyFeatureRegistrar HELOTY_JOIN(g_HelotyFeature, __COUNTER__)(CHelotyFeatureDef{Name, Category, 0, 0, 0, Command});

// Настройки функции. Первым параметром пишется название кнопки (как в HELOTY_FEATURE),
// вторым название настройки, третьим адрес переменной.
//   static bool gs_Ten = true;
//   HELOTY_SETTING_BOOL("Моя функция", "Тень", &gs_Ten)
//   static int gs_Kolvo = 10;
//   HELOTY_SETTING_INT("Моя функция", "Количество", &gs_Kolvo, 1, 50, 1)   (мин, макс, шаг)
//   static float gs_Dlina = 70.0f;
//   HELOTY_SETTING_FLOAT("Моя функция", "Длина", &gs_Dlina, 10.0f, 150.0f, 10.0f)
#define HELOTY_SETTING_BOOL(Feature, Name, Ptr) \
	static CHelotySettingRegistrar HELOTY_JOIN(g_HelotySetting, __COUNTER__)(CHelotySettingDef{Feature, Name, HELOTY_SET_BOOL, Ptr, 0.0f, 1.0f, 1.0f});
#define HELOTY_SETTING_INT(Feature, Name, Ptr, Min, Max, Step) \
	static CHelotySettingRegistrar HELOTY_JOIN(g_HelotySetting, __COUNTER__)(CHelotySettingDef{Feature, Name, HELOTY_SET_INT, Ptr, (float)(Min), (float)(Max), (float)(Step)});
#define HELOTY_SETTING_FLOAT(Feature, Name, Ptr, Min, Max, Step) \
	static CHelotySettingRegistrar HELOTY_JOIN(g_HelotySetting, __COUNTER__)(CHelotySettingDef{Feature, Name, HELOTY_SET_FLOAT, Ptr, (float)(Min), (float)(Max), (float)(Step)});

// Настройка внутри кнопки-функции.
struct CHelotySetting
{
	std::string m_Name;
	int m_Type;
	void *m_pValue;
	float m_Min, m_Max, m_Step;
};

// Одна кнопка в меню.
struct CHelotyModule
{
	std::string m_Name; // название на кнопке
	int m_Category; // в какой панели лежит
	bool m_Enabled; // включена ли сейчас (для обычных переключателей)
	bool m_Button; // true = кнопка-действие: срабатывает один раз и сама "выключается" (как exec)
	float m_FlashUntil; // до какого времени кнопка-действие подсвечена после нажатия
	int m_Key; // забинденная клавиша (0 = нет)
	std::vector<CHelotySetting> m_vSettings; // настройки (окно по ПКМ)

	std::function<void(bool)> m_OnToggle; // один раз при клике (true = включили, false = выключили)
	std::function<void()> m_OnScreenRender; // каждый кадр, рисуем поверх экрана (высота экрана = 300)
	std::function<void()> m_OnWorldRender; // каждый кадр, рисуем в мире игры (координаты карты)
	std::function<std::string()> m_GetLabel; // текст на кнопке, который меняется на лету (необязательно)

	CHelotyModule() :
		m_Category(HCAT_MISC), m_Enabled(false), m_Button(false), m_FlashUntil(0.0f), m_Key(0) {}
};

class CHelotyMenu : public CComponent
{
	// --- меню ---
	std::vector<CHelotyModule> m_vModules;
	vec2 m_aPanelPos[NUM_HCATS];
	bool m_aPanelOpen[NUM_HCATS];
	bool m_Active;
	vec2 m_MousePos;
	int m_Dragging; // номер панели, которую таскаем (-1 нет, 1000 = окно биндов)
	vec2 m_DragOffset;
	bool m_EscWasDown;
	unsigned m_Seed;

	// --- окна: настройки (ПКМ) и бинды ---
	int m_SettingsModule; // у какой кнопки открыто окно настроек (-1 нет)
	vec2 m_SettingsPos;
	int m_BindCapture; // для какой кнопки ждём нажатие клавиши (-1 нет)
	bool m_ShowBinds; // открыто ли окно биндов
	vec2 m_BindsPos;

	// --- всплывающее сообщение ("Название: ON") ---
	std::string m_ToastText;
	float m_ToastUntil;

	// --- вид меню (кастомизация) ---
	int m_Theme; // цвет акцента
	int m_ScaleIdx; // размер меню
	int m_OpacityIdx; // прозрачность панелей
	bool m_Dim; // затемнять экран под меню
	float m_VW, m_VH; // размер "виртуального экрана" меню (считается из разрешения)
	bool m_NeedLayout; // нужно заново расставить панели
	int m_LastW, m_LastH; // прошлое разрешение окна

	void UpdateView();
	void LayoutPanels();
	float PanelHeight(int Category);
	float PopupHeight(const CHelotyModule &Module);
	float BindsHeight();
	bool HandleMove(float x, float y); // движение мыши (общая часть)
	void DrawMenu();

	// --- главное меню (когда клиент не подключён к серверу) ---
	void DrawMainMenu();
	bool MainMenuActive();
	bool MainMenuClick(vec2 P);
	int m_MainTheme; // тема главного меню
	bool m_MainHidden; // скрыто, чтобы показать штатное меню игры

	void Activate(int Index); // нажатие на кнопку (мышью или биндом)
	void Toast(const std::string &Text);
	std::string KeyLabel(int Key);
	std::string SettingLabel(const CHelotySetting &Setting);
	void SetSettingValue(CHelotySetting &Setting, float Value);
	void ChangeSetting(CHelotySetting &Setting, int Dir);
	int FindModule(const std::string &Name);
	bool CanUseBinds();
	void Save(); // сохранить бинды и настройки в файл
	void Load(); // загрузить их

public:
	CHelotyMenu();

#ifdef HELOTY_HAS_SIZEOF
	virtual int Sizeof() const override { return sizeof(*this); }
#endif
	virtual void OnInit() override;
	virtual void OnRender() override;
#if defined(HELOTY_CURSOR_NEW)
	virtual bool OnCursorMove(float x, float y, IInput::ECursorType CursorType) override;
#elif defined(HELOTY_CURSOR_OLD)
	virtual bool OnMouseMove(float x, float y) override;
#endif
	virtual bool OnInput(IInput::CEvent Event) override;

	// Добавить переключатель (вкл/выкл) в меню
	CHelotyModule &AddModule(const char *pName, int Category);
	// Добавить кнопку-действие: нажал, она сработала один раз и сама "выключилась"
	CHelotyModule &AddButton(const char *pName, int Category, std::function<void()> Action);
	// Добавить кнопку, которая выполняет консольную команду (как exec)
	CHelotyModule &AddCommand(const char *pName, int Category, const char *pConsoleLine);

	// Вызывается из CHelotyWorld: рисует мировые функции
	void RenderWorld();

	// ========================================================================
	//  API ДЛЯ ПАКЕТОВ-ФУНКЦИЙ (то, чем пользуются файлы feature_*.h)
	// ========================================================================
	class IGraphics *Gfx(); // графика
	class ITextRender *Txt(); // текст
	float Time(); // секунды с запуска игры
	float FrameTime(); // длительность кадра в секундах
	float ScreenW(); // ширина экрана для экранных функций (высота всегда 300)
	float ScreenH(); // высота экрана для экранных функций (300)
	bool LocalPos(vec2 *pPos); // позиция твоей тии в мире (false, если тии сейчас нет)
	bool IsFreezeAt(vec2 Pos); // есть ли в этой точке карты заморозка (freeze)
	int Raycast(vec2 From, vec2 To, vec2 *pHit, vec2 *pBefore); // луч до первой стены: тип тайла (1 = стена, 3 = нехукаемая) или 0
	bool PredictCore(class CCharacterCore *pCore); // копия физики твоей тии: можно гонять Tick/Move вперёд (false, если тии нет)
	bool AimVec(vec2 *pAim); // куда направлен прицел относительно тии (false, если нет)
	float HookLength(); // дальность хука
	void Exec(const char *pLine); // выполнить консольную команду
	void Rect(float x, float y, float w, float h, float r, float g, float b, float a); // залитый прямоугольник
	void Label(float x, float y, float Size, const char *pText, float r, float g, float b); // текст
	float Rnd(); // случайное число от 0 до 1

	// --- для HUD и списков ---
	const std::vector<CHelotyModule> &Modules() const { return m_vModules; } // все кнопки меню (название, включена ли, клавиша)
	std::string KeyText(int Key) { return KeyLabel(Key); } // название клавиши по её коду
	int Ping(); // твой пинг в мс (-1, если неизвестен)
	float TextW(const char *pText, float Size); // ширина текста при таком размере
	void Accent(float *pR, float *pG, float *pB); // цвет текущей темы меню
	// --- для пакетов (игроки, ввод, соединение) ---
	int LocalId(); // id твоей тии (-1, если нет)
	bool PlayerExists(int Id); // есть ли игрок с таким id
	bool PlayerPos(int Id, vec2 *pPos); // позиция игрока
	const char *PlayerName(int Id); // ник игрока
	const char *PlayerClan(int Id); // клан игрока
	int MaxClients(); // сколько слотов игроков на сервере
	bool KeyDown(int Key); // зажата ли клавиша
	bool Connected(); // подключены ли мы к серверу
	bool Offline(); // полностью отключены
	void SetEnabled(const char *pName, bool On); // включить/выключить кнопку по имени
	bool MenuOpen(); // открыто ли меню
	vec2 MenuMouse(); // курсор меню в координатах экрана высотой 300
};

// Отдельный компонент, который стоит в списке рендера сразу после игроков,
// поэтому в нём координаты мира уже настроены. Трогать не нужно.
class CHelotyWorld : public CComponent
{
public:
#ifdef HELOTY_HAS_SIZEOF
	virtual int Sizeof() const override { return sizeof(*this); }
#endif
	virtual void OnRender() override;
};

#endif
