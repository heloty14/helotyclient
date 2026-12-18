#define HELOTY_SETTING_FLOAT(Feature, Name, Ptr, Min, Max, Step) \
 static CHelotySettingRegistrar HELOTY_JOIN(g_HelotySetting, COUNTER)(CHelotySettingDef{Feature, Name, HELOTY_SET_FLOAT, Ptr, (float)(Min), (float)(Max), (float)(Step)});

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
