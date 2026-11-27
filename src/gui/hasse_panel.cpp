#include "gui/hasse_panel.h"
#include <algorithm>
#include <chrono>
#include <cmath>

void HassePanel::say(const std::string& text, bool error) {
    message = text;
    message_is_error = error;
}

std::string HassePanel::subset_label(const int& mask) {
    if (mask == 0) return "{}"; // В Segoe UI нет глифа пустого множества
    Label label = "{";
    for (int bit = 0; mask >> bit; bit++) {
        if (!((mask >> bit) & 1)) continue;
        if (label.size() > 1) label += ",";
        label += std::to_string(bit + 1);
    }
    return label + "}";
}

template <class T>
DirectedGraph<int> HassePanel::from_order(const PartialOrder<T>& order, const std::function<Label(const T&)>& label, VertexLabels<Label>& names) {
    std::optional<OrderViolation> violation = order.find_violation();
    if (violation) throw std::invalid_argument("Отношение - не частичный порядок");
    for (size_t v = 0; v < order.get_count(); ++v) names.add(label(order.get(v)));
    return order.to_graph();
}

void HassePanel::build_relation() {
    try {
        DirectedGraph<int> next;
        VertexLabels<Label> next_names;
        if (source == DIVISORS) {
            MutableArraySequence<int> numbers;
            for (int number = 1; number <= divisors_limit; number++) numbers.append(number);
            next = from_order<int>(PartialOrder<int>(numbers, [](const int& a, const int& b) { return b % a == 0; }),
                                   number_label, next_names);
        } else if (source == SUBSETS) {
            MutableArraySequence<int> masks;
            for (int mask = 0; mask < (1 << subset_size); mask++) masks.append(mask);
            next = from_order<int>(PartialOrder<int>(masks, [](const int& a, const int& b) { return (a & ~b) == 0; }),
                                   subset_label, next_names);
        } else if (source == PAIRS) {
            parse_graph(pairs_text, next, next_names);
        } else {
            GeneratorParams params;
            params.topology = topologies::dag;
            params.vertex_count = static_cast<size_t>(dag_vertices);
            params.average_degree = dag_degree;
            params.seed = static_cast<unsigned>(seed);
            generate(next, params);
            next_names = numbered_labels(next.get_vertex_count());
        }
        relation = std::move(next);
        names = std::move(next_names);
        say("", false);
        run();
    } catch (const std::exception& error) {
        say(error.what(), true);
    }
}

void HassePanel::run() {
    if (algorithms.hasse.size() == 0) return;
    const auto& chosen = algorithms.hasse[algorithm];
    using Clock = std::chrono::steady_clock;
    auto start = Clock::now();
    diagram = chosen.run(relation, nullptr);
    elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
    trace = StepHistory<int>();
    if (drawable()) chosen.run(relation, append_steps_to(trace)); // Второй прогон - только ради журнала
    player.reset(trace.get_count());
    topo_order.clear();
    if (!diagram->is_valid()) {
        std::string cycle;
        for (size_t index = 0; index < diagram->cycle.get_count(); index++) {
            cycle += names.get(diagram->cycle.get(index)) + " ≤ ";
        }
        say("Не порядок: есть цикл " + cycle + names.get(diagram->cycle.get(0)), true);
    }
    layout();
}

void HassePanel::layout() {
    size_t count = relation.get_vertex_count();
    positions.assign(count, ImVec2(0, 0));
    fit_pending = true;
    if (!diagram || !diagram->is_valid()) {
        for (size_t vertex = 0; vertex < count; vertex++) {
            float angle = 6.2831853f * static_cast<float>(vertex) / static_cast<float>(count);
            float radius = 40.0f + 10.0f * static_cast<float>(count);
            positions[vertex] = ImVec2(std::cos(angle) * radius, std::sin(angle) * radius);
        }
        return;
    }
    size_t height = 0;
    for (size_t vertex = 0; vertex < count; vertex++) height = std::max(height, diagram->level.get(vertex) + 1);
    std::vector<std::vector<size_t>> rows(height);
    for (size_t vertex = 0; vertex < count; vertex++) rows[diagram->level.get(vertex)].push_back(vertex);

    std::vector<std::vector<size_t>> below(count); // Кого покрывает вершина снизу
    std::vector<std::vector<size_t>> above(count);
    for (size_t vertex = 0; vertex < count; vertex++) {
        for (const auto& arc : diagram->covers.edges_from(vertex)) {
            above[vertex].push_back(arc.to);
            below[arc.to].push_back(vertex);
        }
    }
    std::vector<float> column(count, 0);
    auto place = [&](const std::vector<size_t>& row) {
        for (size_t index = 0; index < row.size(); index++) {
            column[row[index]] = static_cast<float>(index) - static_cast<float>(row.size() - 1) * 0.5f;
        }
    };
    auto reorder = [&](std::vector<size_t>& row, const std::vector<std::vector<size_t>>& neighbours) {
        std::vector<float> center(row.size());
        for (size_t index = 0; index < row.size(); index++) {
            const std::vector<size_t>& near = neighbours[row[index]];
            float sum = 0;
            for (size_t other : near) sum += column[other];
            center[index] = near.empty() ? column[row[index]] : sum / static_cast<float>(near.size());
        }
        std::vector<size_t> order(row.size());
        for (size_t index = 0; index < order.size(); index++) order[index] = index;
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return center[a] < center[b]; });
        std::vector<size_t> sorted;
        for (size_t index : order) sorted.push_back(row[index]);
        row = sorted;
        place(row);
    };
    for (const std::vector<size_t>& row : rows) place(row);
    for (int pass = 0; pass < 4; pass++) {
        for (size_t level = 1; level < height; level++) reorder(rows[level], below);
        for (size_t level = height - 1; level-- > 0;) reorder(rows[level], above);
    }
    for (size_t vertex = 0; vertex < count; vertex++) {
        positions[vertex] = ImVec2(column[vertex] * COLUMN_GAP,
                                   -static_cast<float>(diagram->level.get(vertex)) * LEVEL_GAP);
    }
}

std::string HassePanel::labels_of(const MutableArraySequence<size_t>& vertices) const {
    std::string text;
    for (size_t index = 0; index < vertices.get_count(); index++) {
        text += (index ? ", " : "") + names.get(vertices.get(index));
    }
    return text;
}

void HassePanel::draw_source() {
    if (!ImGui::CollapsingHeader("Отношение", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::RadioButton("делители", &source, DIVISORS);
    ImGui::SameLine();
    ImGui::RadioButton("подмножества", &source, SUBSETS);
    ImGui::RadioButton("свои пары", &source, PAIRS);
    ImGui::SameLine();
    ImGui::RadioButton("случайный DAG", &source, RANDOM_DAG);

    if (source == DIVISORS) {
        ImGui::SliderInt("числа 1..n", &divisors_limit, 1, static_cast<int>(DRAW_LIMIT));
        ImGui::TextDisabled("a ≤ b, если a делит b");
    } else if (source == SUBSETS) {
        ImGui::SliderInt("подмножества {1..k}", &subset_size, 0, 8);
        ImGui::TextDisabled("A ≤ B, если A - подмножество B");
    } else if (source == PAIRS) {
        ImGui::TextDisabled("строка «a b» - пара a ≤ b, # - комментарий");
        input_multiline("##pairs", pairs_text, ImVec2(-1, 150.0f * ImGui::GetStyle().FontScaleDpi));
    } else {
        ImGui::SliderInt("вершин", &dag_vertices, 1, static_cast<int>(DRAW_LIMIT));
        ImGui::SliderFloat("средняя степень", &dag_degree, 0, 10, "%.1f");
        ImGui::InputInt("seed", &seed);
    }
    if (ImGui::Button("Построить")) build_relation();
}

void HassePanel::draw_algorithm() {
    if (!ImGui::CollapsingHeader("Алгоритм", ImGuiTreeNodeFlags_DefaultOpen)) return;
    if (algorithms.hasse.size() == 0) {
        ImGui::TextDisabled("Нет алгоритмов построения диаграммы");
        return;
    }
    if (ImGui::BeginCombo("##hasse_algorithm", algorithms.hasse[algorithm].name.c_str())) {
        for (size_t index = 0; index < algorithms.hasse.size(); index++) {
            if (ImGui::Selectable(algorithms.hasse[index].name.c_str(), static_cast<int>(index) == algorithm)) {
                algorithm = static_cast<int>(index);
                run();
            }
        }
        ImGui::EndCombo();
    }
    ImGui::SameLine();
    if (ImGui::Button("Запустить")) run();
    if (!diagram) return;
    ImGui::Text("%.3f мс", elapsed_ms);
    if (player.total > 0) player.draw();
    ImGui::Checkbox("показывать транзитивные пары пунктиром", &show_transitive);
}

void HassePanel::draw_summary() {
    if (!diagram || !diagram->is_valid()) return;
    if (!ImGui::CollapsingHeader("Результат", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGui::Text("Элементов: %zu, пар в отношении: %zu, рёбер Хассе: %zu", relation.get_vertex_count(),
                relation.get_edge_count(), diagram->covers.get_edge_count());
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(IM_COL32(110, 210, 140, 255)));
    ImGui::TextWrapped("Минимальные: %s", labels_of(diagram->minimal).c_str());
    ImGui::PopStyleColor();
    ImGui::PushStyleColor(ImGuiCol_Text, ImGui::ColorConvertU32ToFloat4(IM_COL32(240, 160, 80, 255)));
    ImGui::TextWrapped("Максимальные: %s", labels_of(diagram->maximal).c_str());
    ImGui::PopStyleColor();
    if (algorithms.topo_sorts.size() && ImGui::Button("Топосортировка диаграммы")) {
        TopoResult sorted = algorithms.topo_sorts[0].run(diagram->covers, [this](size_t v) { return names.get(v); }, nullptr);
        topo_order = labels_of(sorted.order);
    }
    if (!topo_order.empty()) ImGui::TextWrapped("%s", topo_order.c_str());
}

std::optional<size_t> HassePanel::vertex_at(ImVec2 screen) const {
    for (size_t vertex = positions.size(); vertex > 0; vertex--) {
        if (length(camera.to_screen(positions[vertex - 1]) - screen) <= RADIUS * camera.zoom) return vertex - 1;
    }
    return std::nullopt;
}

void HassePanel::handle_mouse(bool hovered) {
    ImGuiIO& io = ImGui::GetIO();
    if (hovered && io.MouseWheel != 0) camera.zoom_at(io.MousePos, io.MouseWheel);
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) dragging = vertex_at(io.MousePos);
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (dragging) positions[*dragging] = camera.to_world(io.MousePos);
        else if (hovered) camera.pan(io.MouseDelta);
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) dragging.reset();
}

bool HassePanel::on_cycle(size_t from, size_t to) const {
    const MutableArraySequence<size_t>& cycle = diagram->cycle;
    size_t count = cycle.get_count();
    for (size_t index = 0; index < count; index++) {
        if (cycle.get(index) == from && cycle.get((index + 1) % count) == to) return true;
    }
    return false;
}

void HassePanel::draw_canvas() {
    ImVec2 size = ImGui::GetContentRegionAvail();
    if (size.x < 50 || size.y < 50) return;
    ImGui::InvisibleButton("##hasse_canvas", size);
    bool hovered = ImGui::IsItemHovered();
    ImVec2 corner = ImGui::GetItemRectMin();
    camera.origin = corner;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(corner, corner + size, CANVAS_FILL, 6.0f);
    draw->PushClipRect(corner, corner + size, true);
    if (!drawable() || !diagram) {
        draw_centered_text(draw, corner + size * 0.5f, ImGui::GetFontSize(), TEXT_COLOR,
                                diagram ? "Больше " + std::to_string(DRAW_LIMIT) + " элементов не рисуем"
                                        : "Постройте отношение");
        draw->PopClipRect();
        return;
    }
    if (fit_pending) {
        camera.fit(positions, size, 60);
        fit_pending = false;
    }
    handle_mouse(hovered);

    float zoom = camera.zoom;
    float radius = RADIUS * zoom;
    float thickness = 2.0f * std::clamp(zoom, 0.5f, 1.5f);
    if (!diagram->is_valid()) {
        // Порядка нет: рисуем само отношение, цикл - красным
        for (size_t vertex = 0; vertex < relation.get_vertex_count(); vertex++) {
            for (const auto& arc : relation.edges_from(vertex)) {
                size_t to = arc.to;
                if (to == vertex) continue;
                bool bad = on_cycle(vertex, to);
                draw_edge(draw, camera.to_screen(positions[vertex]), camera.to_screen(positions[to]), radius,
                               radius, bad ? ERROR_COLOR : EDGE_COLOR, bad ? 3.0f : 1.5f, true, 3.0f * zoom);
            }
        }
    } else {
        // Шаги журнала до текущего: Keep - ребро диаграммы, Drop - транзитивная пара
        bool finished = player.step == player.total;
        for (size_t index = 0; index < player.step; index++) {
            const AlgorithmStep<int>& step = trace.get(index);
            ImVec2 from = camera.to_screen(positions[step.vertex]);
            ImVec2 to = camera.to_screen(positions[step.target]);
            bool current = !finished && index + 1 == player.step;
            if (step.kind == StepKind::Keep) {
                draw_edge(draw, from, to, radius, radius, current ? ACCENT : VERTEX_BORDER,
                               current ? thickness * 1.8f : thickness, false);
            } else if (step.kind == StepKind::Drop && (show_transitive || current)) {
                draw_dashed(draw, from, to, current ? ERROR_COLOR : IM_COL32(140, 100, 100, 200),
                                 current ? thickness : 1.0f, 6.0f * zoom);
            }
        }
    }

    float font = ImGui::GetFontSize() * std::clamp(zoom, 0.6f, 1.4f);
    for (size_t vertex = 0; vertex < relation.get_vertex_count(); vertex++) {
        ImVec2 center = camera.to_screen(positions[vertex]);
        ImU32 fill = VERTEX_FILL;
        if (diagram->is_valid()) {
            if (diagram->covers.edges_from(vertex).empty()) fill = MAX_FILL;
            bool is_minimal = false;
            for (size_t index = 0; index < diagram->minimal.get_count(); index++) {
                if (diagram->minimal.get(index) == vertex) is_minimal = true;
            }
            if (is_minimal) fill = MIN_FILL;
        }
        const Label& label = names.get(vertex);
        float width = std::max(radius, ImGui::GetFont()->CalcTextSizeA(font, 1e9f, 0, label.c_str()).x * 0.5f + 6.0f * zoom);
        draw->AddRectFilled(center - ImVec2(width, radius * 0.8f), center + ImVec2(width, radius * 0.8f), fill, radius * 0.8f);
        draw->AddRect(center - ImVec2(width, radius * 0.8f), center + ImVec2(width, radius * 0.8f), VERTEX_BORDER,
                      radius * 0.8f, 0, 1.5f);
        draw_centered_text(draw, center, font, TEXT_COLOR, label);
    }
    draw->PopClipRect();
}

void HassePanel::draw() {
    float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::BeginChild("##hasse_controls", ImVec2(430.0f * scale, 0), ImGuiChildFlags_Borders);
    draw_source();
    draw_algorithm();
    show_message(message, message_is_error);
    draw_summary();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("##hasse_view");
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("Снизу - минимальные (зелёные), сверху - максимальные (оранжевые). "
                        "Перетаскивание - двигать, колесо - масштаб");
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton("Разложить заново")) layout();
    ImGui::SameLine();
    if (ImGui::SmallButton("Вписать")) fit_pending = true;
    draw_canvas();
    ImGui::EndChild();
}
