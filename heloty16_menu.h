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
