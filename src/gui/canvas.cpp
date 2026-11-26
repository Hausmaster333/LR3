#include "gui/canvas.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <stdexcept>

float length(ImVec2 vector) {
    return std::sqrt(vector.x * vector.x + vector.y * vector.y);
}

// ---------- Camera ----------

void Camera::fit(const std::vector<ImVec2>& points, ImVec2 size, float margin) {
    if (points.empty() || size.x <= 0 || size.y <= 0) return;
    ImVec2 low = points[0];
    ImVec2 high = points[0];
    for (const ImVec2& point : points) {
        low = ImVec2(std::min(low.x, point.x), std::min(low.y, point.y));
        high = ImVec2(std::max(high.x, point.x), std::max(high.y, point.y));
    }
    ImVec2 extent = high - low + ImVec2(2 * margin, 2 * margin);
    zoom = std::clamp(std::min(size.x / extent.x, size.y / extent.y), 0.05f, 3.0f);
    ImVec2 center = (low + high) * 0.5f;
    offset = center - size * (0.5f / zoom);
}

void Camera::zoom_at(ImVec2 screen, float wheel) {
    ImVec2 anchor = to_world(screen);
    zoom = std::clamp(zoom * (wheel > 0 ? 1.15f : 1.0f / 1.15f), 0.05f, 5.0f);
    offset = anchor - (screen - origin) / zoom;
}

// ---------- Рисование ----------

void draw_edge(ImDrawList* draw, ImVec2 from, ImVec2 to, float from_radius, float to_radius,
               ImU32 color, float thickness, bool arrow, float shift) {
    ImVec2 delta = to - from;
    float distance = length(delta);
    if (distance < from_radius + to_radius + 1) return;
    ImVec2 direction = delta / distance;
    ImVec2 normal(-direction.y, direction.x);
    ImVec2 start = from + direction * from_radius + normal * shift;
    ImVec2 end = to - direction * to_radius + normal * shift;
    if (!arrow) {
        draw->AddLine(start, end, color, thickness);
        return;
    }
    float head = 5.0f + 2.5f * thickness;
    ImVec2 base = end - direction * head;
    draw->AddLine(start, base, color, thickness);
    draw->AddTriangleFilled(end, base + normal * (head * 0.5f), base - normal * (head * 0.5f), color);
}

void draw_dashed(ImDrawList* draw, ImVec2 from, ImVec2 to, ImU32 color, float thickness, float dash) {
    float distance = length(to - from);
    if (distance < 1) return;
    ImVec2 direction = (to - from) / distance;
    for (float position = 0; position < distance; position += 2 * dash) {
        float end = std::min(position + dash, distance);
        draw->AddLine(from + direction * position, from + direction * end, color, thickness);
    }
}

void draw_centered_text(ImDrawList* draw, ImVec2 center, float font_size, ImU32 color, const std::string& text) {
    ImVec2 size = ImGui::GetFont()->CalcTextSizeA(font_size, 1e9f, 0, text.c_str());
    draw->AddText(nullptr, font_size, center - size * 0.5f, color, text.c_str());
}

// ---------- Ввод текста и файлы ----------

// Буфер растёт по запросу ImGui
static int resize_callback(ImGuiInputTextCallbackData* data) {
    if (data->EventFlag == ImGuiInputTextFlags_CallbackResize) {
        std::string* text = static_cast<std::string*>(data->UserData);
        text->resize(static_cast<size_t>(data->BufTextLen));
        data->Buf = text->data();
    }
    return 0;
}

bool input_multiline(const char* id, std::string& text, ImVec2 size) {
    return ImGui::InputTextMultiline(id, text.data(), text.capacity() + 1, size,
                                     ImGuiInputTextFlags_CallbackResize | ImGuiInputTextFlags_AllowTabInput,
                                     resize_callback, &text);
}

bool input_line(const char* id, std::string& text) {
    return ImGui::InputText(id, text.data(), text.capacity() + 1, ImGuiInputTextFlags_CallbackResize,
                            resize_callback, &text);
}

void write_file(const std::string& path, const std::string& text) {
    std::FILE* file = std::fopen(path.c_str(), "wb");
    if (file == nullptr) throw std::runtime_error("Не записать " + path);
    size_t written = std::fwrite(text.data(), 1, text.size(), file);
    std::fclose(file);
    if (written != text.size()) throw std::runtime_error("Не записать " + path);
}

// ---------- StepPlayer ----------

bool StepPlayer::draw() {
    size_t before = step;
    if (ImGui::Button("В начало")) {
        step = 0;
        playing = false;
    }
    ImGui::SameLine();
    if (ImGui::Button("Шаг") && step < total) step++;
    ImGui::SameLine();
    if (ImGui::Button(playing ? "Пауза" : "Пуск")) {
        if (!playing && step == total) step = 0;
        playing = !playing;
        last_time = ImGui::GetTime();
    }
    ImGui::SameLine();
    if (ImGui::Button("В конец")) {
        step = total;
        playing = false;
    }
    int position = static_cast<int>(step);
    ImGui::SetNextItemWidth(-1);
    if (ImGui::SliderInt("##step", &position, 0, static_cast<int>(total), "шаг %d")) {
        step = static_cast<size_t>(position);
    }
    ImGui::SetNextItemWidth(160);
    ImGui::SliderFloat("шагов в секунду", &steps_per_second, 1, 60, "%.0f");

    if (playing) {
        double now = ImGui::GetTime();
        while (step < total && now - last_time >= 1.0 / steps_per_second) {
            step++;
            last_time += 1.0 / steps_per_second;
        }
        if (step == total) playing = false;
    }
    return step != before;
}

void show_message(const std::string& text, bool error) {
    if (text.empty()) return;
    if (error) {
        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(1.0f, 0.45f, 0.45f, 1.0f));
        ImGui::TextWrapped("%s", text.c_str());
        ImGui::PopStyleColor();
    } else {
        ImGui::TextWrapped("%s", text.c_str());
    }
}
