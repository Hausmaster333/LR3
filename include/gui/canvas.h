#ifndef CANVAS_H
#define CANVAS_H

#include "imgui.h"
#include <string>
#include <vector>

// Общее для холстов графа и диаграммы Хассе: камера, рисование дуг и вершин, ввод текста,
// файлы и проигрыватель шагов алгоритма

constexpr ImU32 CANVAS_FILL = IM_COL32(24, 27, 34, 255);
constexpr ImU32 EDGE_COLOR = IM_COL32(120, 130, 150, 255);
constexpr ImU32 VERTEX_FILL = IM_COL32(44, 52, 70, 255);
constexpr ImU32 VERTEX_BORDER = IM_COL32(150, 180, 230, 255);
constexpr ImU32 TEXT_COLOR = IM_COL32(235, 238, 245, 255);
constexpr ImU32 NOTE_COLOR = IM_COL32(255, 210, 120, 255);
constexpr ImU32 ACCENT = IM_COL32(255, 170, 60, 255); // Текущая вершина, путь
constexpr ImU32 DONE_FILL = IM_COL32(40, 90, 150, 255); // Обработанная вершина
constexpr ImU32 QUEUED_BORDER = IM_COL32(240, 220, 90, 255); // Вершина в очереди
constexpr ImU32 SOURCE_BORDER = IM_COL32(90, 220, 120, 255);
constexpr ImU32 ERROR_COLOR = IM_COL32(240, 80, 80, 255);
constexpr ImU32 MIN_FILL = IM_COL32(40, 120, 70, 255);
constexpr ImU32 MAX_FILL = IM_COL32(150, 90, 30, 255);

float length(ImVec2 vector);

// Мировые координаты -> экран: сдвиг и масштаб, колесо масштабирует вокруг курсора
struct Camera {
    ImVec2 offset{0, 0}; // Мировая точка в левом верхнем углу холста
    float zoom = 1.0f;
    ImVec2 origin{0, 0}; // Левый верхний угол холста на экране, обновляется каждый кадр

    ImVec2 to_screen(ImVec2 world) const { return origin + (world - offset) * zoom; }
    ImVec2 to_world(ImVec2 screen) const { return offset + (screen - origin) / zoom; }

    void fit(const std::vector<ImVec2>& points, ImVec2 size, float margin); // Все точки в кадр
    void zoom_at(ImVec2 screen, float wheel);
    void pan(ImVec2 screen_delta) { offset = offset - screen_delta / zoom; }
};

// Отрезок от края одного кружка до края другого; shift сдвигает вбок, чтобы встречные
// дуги u -> v и v -> u не сливались
void draw_edge(ImDrawList* draw, ImVec2 from, ImVec2 to, float from_radius, float to_radius,
               ImU32 color, float thickness, bool arrow, float shift = 0);
void draw_dashed(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 color, float thickness, float dash);
void draw_centered_text(ImDrawList* draw, ImVec2 center, float font_size, ImU32 color, const std::string& text);

// Поля ввода для std::string произвольной длины
bool input_multiline(const char* id, std::string& text, ImVec2 size);
bool input_line(const char* id, std::string& text);

// Экспорт текста графа.
void write_file(const std::string& path, const std::string& text);

// Пошаговый показ: step - сколько шагов журнала уже проиграно, total - конец
struct StepPlayer {
    size_t step = 0;
    size_t total = 0;
    bool playing = false;
    float steps_per_second = 4.0f;
    double last_time = 0;

    // Новый журнал; сразу показываем итог, проигрывание - по желанию
    void reset(size_t steps) {
        total = steps;
        step = steps;
        playing = false;
    }

    bool draw(); // Кнопки и ползунок; true, если шаг сменился
};

// Текст на всю ширину; ошибка - красным
void show_message(const std::string& text, bool error);

#endif
