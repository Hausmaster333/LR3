#include "gui/graph_panel.h"
#include "metro/map.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <map>

template <class W>
void GraphPanel<W>::say(const std::string& text, bool error) {
    message = text;
    message_is_error = error;
}

template <class W>
void GraphPanel<W>::clear_results() {
    path_result.reset();
    topo_result.reset();
    area.reset();
    path_trace = StepHistory<W>();
    topo_trace = StepHistory<Label>();
    player.reset(0);
    view = StepView();
}

template <class W>
UnqPtr<Graph<W>> GraphPanel<W>::empty_graph(bool is_directed) const {
    if (is_directed) return UnqPtr<DirectedGraph<W>>::make();
    return UnqPtr<UndirectedGraph<W>>::make();
}

template <class W>
const DirectedGraph<W>& GraphPanel<W>::as_directed() const {
    if (!graph->is_directed()) throw std::invalid_argument("Топосортировка - только для ориентированного графа");
    return static_cast<const DirectedGraph<W>&>(*graph);
}

template <class W>
void GraphPanel<W>::replace_graph(UnqPtr<Graph<W>> next, VertexLabels<Label> next_names, bool grid) {
    graph = std::move(next);
    names = std::move(next_names);
    size_t count = graph->get_vertex_count();
    source.reset();
    destination.reset();
    dragging.reset();
    if (count > 0) {
        source = 0;
        destination = count - 1;
    }
    clear_results();
    positions.assign(count, ImVec2(0, 0));
    if (grid) {
        size_t columns = grid_columns(count);
        for (size_t vertex = 0; vertex < count; vertex++) {
            positions[vertex] = ImVec2(static_cast<float>(vertex % columns) * 70.0f,
                                       static_cast<float>(vertex / columns) * 70.0f);
        }
    } else {
        float radius = 40.0f + 12.0f * static_cast<float>(count);
        for (size_t vertex = 0; vertex < count; vertex++) {
            float angle = 6.2831853f * static_cast<float>(vertex) / static_cast<float>(count ? count : 1);
            positions[vertex] = ImVec2(std::cos(angle) * radius, std::sin(angle) * radius);
        }
        start_layout();
    }
    fit_pending = true;
    if (graph->get_edge_count() <= TEXT_LIMIT) text = format_graph(*graph, names);
}

template <class W>
void GraphPanel<W>::start_layout() {
    if (!drawable()) return;
    layout_iterations = 300;
    temperature = 60;
}

template <class W>
void GraphPanel<W>::layout_step() {
    size_t count = positions.size();
    if (count < 2) {
        layout_iterations = 0;
        return;
    }
    const float ideal = 90.0f;
    std::vector<ImVec2> shift(count, ImVec2(0, 0));
    for (size_t first = 0; first < count; first++) {
        for (size_t second = first + 1; second < count; second++) {
            ImVec2 delta = positions[first] - positions[second];
            float distance = std::max(length(delta), 1.0f);
            ImVec2 push = delta * (ideal * ideal / (distance * distance));
            shift[first] += push;
            shift[second] -= push;
        }
    }
    for (size_t vertex = 0; vertex < count; vertex++) {
        for (const auto& arc : graph->edges_from(vertex)) {
            size_t other = arc.to;
            if (other == vertex) continue;
            ImVec2 delta = positions[vertex] - positions[other];
            ImVec2 pull = delta * (length(delta) / ideal);
            shift[vertex] -= pull;
            shift[other] += pull;
        }
    }
    for (size_t vertex = 0; vertex < count; vertex++) {
        if (vertex == dragging) continue;
        float distance = length(shift[vertex]);
        if (distance > 0) positions[vertex] += shift[vertex] * (std::min(distance, temperature) / distance);
    }
    temperature = std::max(temperature * 0.985f, 1.0f);
    layout_iterations--;
}

template <class W>
void GraphPanel<W>::generate_graph() {
    try {
        generator.topology = graph_topologies[topology].topology;
        generator.vertex_count = static_cast<size_t>(vertex_count);
        UnqPtr<Graph<W>> next = empty_graph(directed);
        generate(*next, generator);
        replace_graph(std::move(next), numbered_labels(generator.vertex_count), graph_topologies[topology].grid_layout);
        say("Сгенерировано: " + std::to_string(graph->get_vertex_count()) + " вершин, "
            + std::to_string(graph->get_edge_count()) + " рёбер", false);
    } catch (const std::exception& error) {
        say(std::string("Ошибка генерации: ") + error.what(), true);
    }
}

template <class W>
void GraphPanel<W>::apply_text() {
    try {
        UnqPtr<Graph<W>> next = empty_graph(directed);
        VertexLabels<Label> next_names;
        parse_graph(text, *next, next_names);
        std::map<Label, ImVec2> old_positions;
        for (size_t vertex = 0; vertex < positions.size(); vertex++) {
            old_positions[names.get(vertex)] = positions[vertex];
        }
        auto keep_station = [&](std::optional<size_t> station) {
            return station ? next_names.find(names.get(*station)) : std::nullopt;
        };
        auto next_source = keep_station(source);
        auto next_destination = keep_station(destination);
        replace_graph(std::move(next), std::move(next_names), false);
        if (next_source) source = next_source;
        if (next_destination) destination = next_destination;

        bool all_known = true;
        for (size_t vertex = 0; vertex < graph->get_vertex_count(); vertex++) {
            auto found = old_positions.find(names.get(vertex));
            if (found != old_positions.end()) positions[vertex] = found->second;
            else all_known = false;
        }
        if (all_known) {
            layout_iterations = 0;
            fit_pending = false;
        }
        say("Граф из текста: " + std::to_string(graph->get_vertex_count()) + " вершин, "
            + std::to_string(graph->get_edge_count()) + " рёбер", false);
    } catch (const std::exception& error) {
        say(error.what(), true);
    }
}

template <class W>
void GraphPanel<W>::run() {
    clear_results();
    try {
        using Clock = std::chrono::steady_clock;
        bool record = drawable();
        if (task != TOPO) {
            if (!source) throw std::invalid_argument("Выберите стартовую вершину щелчком");
            const auto& algorithm = algorithms.paths[path_algorithm];
            auto start = Clock::now();
            path_result = algorithm.run(*graph, *source, nullptr);
            if (task == METRO_AREA) {
                area = metro_order(*graph, *path_result, W(minute_limit));
                elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                queue_arity = 0;
                say("", false);
                return;
            }
            elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            queue_arity = algorithm.queue_arity;
            if (record) algorithm.run(*graph, *source, append_steps_to(path_trace)); // Второй прогон - только ради журнала
            player.reset(path_trace.get_count());
            player.step = 0;
            say(path_result->has_negative_cycle() ? "Найден отрицательный цикл: расстояния не определены"
                                                  : "Щёлкните вершину, чтобы увидеть путь до неё", false);
        } else {
            const DirectedGraph<W>& directed_graph = as_directed();
            const auto& algorithm = algorithms.topo_sorts[topo_algorithm];
            auto start = Clock::now();
            auto priority = [this](size_t v) { return names.get(v); };
            topo_result = algorithm.run(directed_graph, priority, nullptr);
            elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            queue_arity = algorithm.queue_arity;
            if (record) algorithm.run(directed_graph, priority, append_steps_to(topo_trace));
            player.reset(topo_trace.get_count());
            say(topo_result->has_cycle() ? "Есть цикл - топологического порядка нет" : "", topo_result->has_cycle());
        }
        rebuild_view();
    } catch (const std::exception& error) {
        clear_results();
        say(error.what(), true);
    }
}

template <class W>
void GraphPanel<W>::rebuild_view() {
    size_t count = graph->get_vertex_count();
    view = StepView();
    view.mark.assign(count, 0);
    view.note.assign(count, "");
    if (!drawable()) return;

    if (path_result) {
        for (size_t vertex = 0; vertex < count; vertex++) view.note[vertex] = "∞";
        view.note[path_result->source] = Traits::to_string(Traits::zero());
        std::optional<PriorityQueue<size_t, W>> queue;
        if (queue_arity > 0) queue.emplace(queue_arity);
        for (size_t index = 0; index < player.step; index++) {
            const AlgorithmStep<W>& step = path_trace.get(index);
            view.arc.reset();
            switch (step.kind) {
                case StepKind::Push:
                    if (queue) queue->enqueue(step.vertex, step.priority);
                    view.mark[step.vertex] = std::max(view.mark[step.vertex], 1);
                    break;
                case StepKind::Pop:
                    if (queue) queue->dequeue();
                    break;
                case StepKind::Visit:
                    view.mark[step.vertex] = 2;
                    view.current = step.vertex;
                    break;
                case StepKind::Skip:
                case StepKind::Relax:
                    if (index + 1 == player.step && step.edge_weight.has_value()) {
                        view.checked_arc = true;
                        view.improved = step.kind == StepKind::Relax;
                        view.comparison = names.get(step.vertex) + " → " + names.get(step.target)
                            + ": " + view.note[step.vertex] + " + " + Traits::to_string(*step.edge_weight)
                            + " = " + Traits::to_string(step.priority) + ". Было: " + view.note[step.target]
                            + (view.improved ? ". Обновляем." : ". Оставляем прежнее.");
                    }
                    if (step.kind == StepKind::Relax) view.note[step.target] = Traits::to_string(step.priority);
                    view.current = step.vertex;
                    view.arc = std::make_pair(step.vertex, step.target);
                    break;
                default:
                    break;
            }
        }
        if (queue) {
            for (size_t index = 0; index < queue->get_count(); index++) {
                view.queue.push_back({names.get(queue->peek(index)), Traits::to_string(queue->peek_priority(index))});
            }
        }
    } else if (topo_result) {
        std::vector<size_t> in_degree(count, 0);
        for (size_t vertex = 0; vertex < count; vertex++) {
            for (const auto& arc : graph->edges_from(vertex)) in_degree[arc.to]++;
        }
        if (algorithms.topo_sorts[topo_algorithm].show_in_degrees) {
            for (size_t vertex = 0; vertex < count; vertex++) view.note[vertex] = "вх " + std::to_string(in_degree[vertex]);
        }
        std::optional<PriorityQueue<size_t, Label>> queue;
        if (queue_arity > 0) queue.emplace(queue_arity);
        size_t finished = 0;
        for (size_t index = 0; index < player.step; index++) {
            const AlgorithmStep<Label>& step = topo_trace.get(index);
            view.arc.reset();
            switch (step.kind) {
                case StepKind::Push:
                    if (queue) queue->enqueue(step.vertex, step.priority);
                    view.mark[step.vertex] = 1;
                    break;
                case StepKind::Pop:
                    if (queue) queue->dequeue();
                    view.current = step.vertex;
                    break;
                case StepKind::Visit:
                    view.mark[step.vertex] = 1;
                    view.current = step.vertex;
                    break;
                case StepKind::AppendToOrder:
                case StepKind::Done:
                    view.mark[step.vertex] = 2;
                    view.current = step.vertex;
                    view.note[step.vertex] = (step.kind == StepKind::AppendToOrder ? "#" : "выход ") + std::to_string(++finished);
                    break;
                case StepKind::Relax:
                    in_degree[step.target]--;
                    view.note[step.target] = "вх " + std::to_string(in_degree[step.target]);
                    view.arc = std::make_pair(step.vertex, step.target);
                    break;
                default:
                    break;
            }
        }
        if (queue) {
            for (size_t index = 0; index < queue->get_count(); index++) {
                view.queue.push_back({names.get(queue->peek(index)), queue->peek_priority(index)});
            }
        }
        // В конце - итоговые номера в топологическом порядке
        if (player.step == player.total && !topo_result->has_cycle()) {
            for (size_t index = 0; index < topo_result->order.get_count(); index++) {
                view.note[topo_result->order.get(index)] = "#" + std::to_string(index + 1);
            }
        }
    }
}

template <class W>
void GraphPanel<W>::metro_example() {
    directed = false;
    auto metro = empty_graph(directed);
    auto station_names = metro::populate(*metro);
    replace_graph(std::move(metro), std::move(station_names), true);
    for (size_t i = 0; i < positions.size(); ++i) positions[i] = ImVec2(metro::stations[i].x, metro::stations[i].y);
    layout_iterations = 0;
    task = PATHS;
    source = names.find("Охотный ряд · 1");
    destination = names.find("Киевская · 5");
    message.clear();
}

template <class W>
void GraphPanel<W>::draw_input() {
    if (ImGui::Checkbox("Ориентированный", &directed) && graph->is_directed() != directed) {
        // Тот же список рёбер в граф другого вида
        std::string saved = text;
        text = format_graph(*graph, names);
        apply_text();
        if (message_is_error) text = saved;
    }

    if (ImGui::CollapsingHeader("Генератор", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* preview = graph_topologies[topology].topology.name;
        if (ImGui::BeginCombo("топология", preview)) {
            for (int index = 0; index < static_cast<int>(std::size(graph_topologies)); index++) {
                if (ImGui::Selectable(graph_topologies[index].topology.name, index == topology)) topology = index;
            }
            ImGui::EndCombo();
        }
        ImGui::SliderInt("вершин", &vertex_count, 1, 200000, "%d", ImGuiSliderFlags_Logarithmic);
        float degree = static_cast<float>(generator.average_degree);
        if (ImGui::SliderFloat("средняя степень", &degree, 0, 20, "%.1f")) generator.average_degree = degree;
        float low = static_cast<float>(generator.min_weight);
        float high = static_cast<float>(generator.max_weight);
        if (ImGui::DragFloatRange2("веса", &low, &high, 0.5f, -1000, 1000, "от %.1f", "до %.1f")) {
            generator.min_weight = low;
            generator.max_weight = high;
        }
        float negative = static_cast<float>(generator.negative_share);
        if (ImGui::SliderFloat("доля отрицательных", &negative, 0, 1, "%.2f")) generator.negative_share = negative;
        int seed = static_cast<int>(generator.seed);
        if (ImGui::InputInt("seed", &seed)) generator.seed = static_cast<unsigned>(seed);
        if (ImGui::Button("Сгенерировать")) generate_graph();
    }

    if (ImGui::CollapsingHeader("Редактор списка рёбер")) {
        ImGui::TextDisabled("строка: «откуда куда вес», вес по умолчанию 1, # - комментарий");
        input_multiline("##edges", text, ImVec2(-1, 120.0f * ImGui::GetStyle().FontScaleDpi));
        if (ImGui::Button("Применить")) apply_text();
        ImGui::SameLine();
        if (ImGui::Button("Восстановить из графа")) text = format_graph(*graph, names);
        ImGui::SetNextItemWidth(-160.0f * ImGui::GetStyle().FontScaleDpi);
        input_line("##export_path", file_path);
        ImGui::SameLine();
        if (ImGui::Button("Сохранить граф")) {
            try {
                write_file(file_path, format_graph(*graph, names));
                say("Сохранено: " + file_path, false);
            } catch (const std::exception& error) {
                say(error.what(), true);
            }
        }
    }
}

template <class W>
bool GraphPanel<W>::choose_station(const char* label, std::optional<size_t>& station) {
    const char* preview = station ? names.get(*station).c_str() : "Выберите вершину";
    if (!ImGui::BeginCombo(label, preview)) return false;
    bool changed = false;
    ImGuiListClipper rows;
    rows.Begin(static_cast<int>(graph->get_vertex_count()));
    if (station) rows.IncludeItemByIndex(static_cast<int>(*station));
    while (rows.Step()) {
        for (int row = rows.DisplayStart; row < rows.DisplayEnd; ++row) {
            size_t vertex = static_cast<size_t>(row);
            if (ImGui::Selectable(names.get(vertex).c_str(), vertex == station) && vertex != station) {
                station = vertex;
                changed = true;
            }
            if (vertex == station) ImGui::SetItemDefaultFocus();
        }
    }
    ImGui::EndCombo();
    return changed;
}

template <class W>
void GraphPanel<W>::draw_algorithm() {
    if (!ImGui::CollapsingHeader("Алгоритм", ImGuiTreeNodeFlags_DefaultOpen)) return;

    int previous_task = task;
    ImGui::RadioButton("Кратчайшие пути", &task, PATHS);
    if (metro_mode) {
        ImGui::RadioButton("Зона доступности и диаграмма Хассе", &task, METRO_AREA);
        if (task == METRO_AREA && ImGui::InputInt("Лимит, мин", &minute_limit)) {
            minute_limit = std::max(0, minute_limit);
            clear_results();
        }
    } else {
        ImGui::BeginDisabled(!graph->is_directed());
        ImGui::RadioButton("Топосортировка", &task, TOPO);
        ImGui::EndDisabled();
    }
    if (!graph->is_directed() && task == TOPO) task = PATHS;
    if (task != previous_task) clear_results();
    if ((task == TOPO ? algorithms.topo_sorts.size() : algorithms.paths.size()) == 0) {
        ImGui::TextDisabled("Нет алгоритмов для выбранной задачи");
        return;
    }

    if (task != TOPO) {
        const char* preview = algorithms.paths[path_algorithm].name.c_str();
        if (ImGui::BeginCombo("Метод поиска", preview)) {
            for (size_t index = 0; index < algorithms.paths.size(); index++) {
                if (ImGui::Selectable(algorithms.paths[index].name.c_str(), static_cast<int>(index) == path_algorithm)) {
                    clear_results();
                    path_algorithm = static_cast<int>(index);
                }
            }
            ImGui::EndCombo();
        }
        if (choose_station("Откуда", source)) clear_results();
        if (task == PATHS) choose_station("Куда", destination);
    } else {
        const char* preview = algorithms.topo_sorts[topo_algorithm].name.c_str();
        if (ImGui::BeginCombo("##topo_algorithm", preview)) {
            for (size_t index = 0; index < algorithms.topo_sorts.size(); index++) {
                if (ImGui::Selectable(algorithms.topo_sorts[index].name.c_str(), static_cast<int>(index) == topo_algorithm)) {
                    clear_results();
                    topo_algorithm = static_cast<int>(index);
                }
            }
            ImGui::EndCombo();
        }
    }

    if (ImGui::Button("Запустить")) run();
    if (path_result || topo_result) {
        ImGui::SameLine();
        ImGui::Text("%.3f мс", elapsed_ms);
        if (player.total > 0 && player.draw()) rebuild_view();
        if (!view.comparison.empty()) {
            ImGui::TextWrapped("%s", view.comparison.c_str());
        }
        draw_queue();
    }
}

template <class W>
void GraphPanel<W>::draw_queue() {
    if (queue_arity == 0 || player.total == 0) return;
    ImGui::Text("Очередь (массив %zu-арной кучи): %zu", queue_arity, view.queue.size());
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;
    if (!ImGui::BeginTable("##queue", 3, flags, ImVec2(0, 130.0f * ImGui::GetStyle().FontScaleDpi))) return;
    ImGui::TableSetupColumn("№");
    ImGui::TableSetupColumn("вершина");
    ImGui::TableSetupColumn("приоритет");
    ImGui::TableHeadersRow();
    for (size_t index = 0; index < view.queue.size(); index++) {
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::Text("%zu", index);
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(view.queue[index].first.c_str());
        ImGui::TableNextColumn();
        ImGui::TextUnformatted(view.queue[index].second.c_str());
    }
    ImGui::EndTable();
}

template <class W>
void GraphPanel<W>::draw_results() {
    if (!path_result && !topo_result) return;
    if (path_result && player.step < player.total) return;
    if (!ImGui::CollapsingHeader("Результат", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;

    if (area) {
        ImGui::TextWrapped("За %d мин доступно: %zu станций, кроме старта. Стрелки показывают связи диаграммы Хассе.", minute_limit, area->diagram.covers.get_vertex_count() - 1);
        for (size_t i = 0; i < area->diagram.covers.get_vertex_count(); ++i) {
            size_t v = area->stations.get(i);
            ImGui::BulletText("%s — %g мин%s", names.get(v).c_str(),
                              Traits::to_double(path_result->distance.get(v)),
                              area->diagram.covers.edges_from(i).empty() ? " (максимальная)" : "");
        }
        return;
    }
    if (path_result) {
        if (path_result->has_negative_cycle()) {
            std::string cycle;
            for (size_t index = 0; index < path_result->negative_cycle.get_count(); index++) {
                cycle += names.get(path_result->negative_cycle.get(index)) + " → ";
            }
            cycle += names.get(path_result->negative_cycle.get(0));
            show_message("Отрицательный цикл: " + cycle, true);
            return;
        }
        if (destination && path_result->is_reachable(*destination)) {
            MutableArraySequence<size_t> path = path_result->path_to(*destination);
            std::string line;
            for (size_t index = 0; index < path.get_count(); index++) {
                line += (index ? " → " : "") + names.get(path.get(index));
            }
            ImGui::TextWrapped("Путь: %s, длина %s", line.c_str(),
                               Traits::to_string(path_result->distance.get(*destination)).c_str());
        }
        if (destination && !path_result->is_reachable(*destination))
            ImGui::TextWrapped("До станции %s пути нет", names.get(*destination).c_str());
        if (!ImGui::BeginTable("##distances", 3, flags, ImVec2(0, 220.0f * ImGui::GetStyle().FontScaleDpi))) return;
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("вершина");
        ImGui::TableSetupColumn("расстояние");
        ImGui::TableSetupColumn("откуда");
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(graph->get_vertex_count()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
                size_t vertex = static_cast<size_t>(row);
                bool has_parent = vertex != path_result->source && path_result->is_reachable(vertex);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(names.get(vertex).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Traits::to_string(path_result->distance.get(vertex)).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(has_parent ? names.get(path_result->parent.get(vertex)).c_str() : "-");
            }
        }
        ImGui::EndTable();
    } else {
        const MutableArraySequence<size_t>& vertices = topo_result->has_cycle() ? topo_result->cycle : topo_result->order;
        if (topo_result->has_cycle()) {
            std::string cycle;
            for (size_t index = 0; index < vertices.get_count(); index++) cycle += names.get(vertices.get(index)) + " → ";
            show_message("Цикл: " + cycle + names.get(vertices.get(0)), true);
            return;
        }
        if (!ImGui::BeginTable("##order", 2, flags, ImVec2(0, 220.0f * ImGui::GetStyle().FontScaleDpi))) return;
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("№");
        ImGui::TableSetupColumn("вершина");
        ImGui::TableHeadersRow();
        ImGuiListClipper clipper;
        clipper.Begin(static_cast<int>(vertices.get_count()));
        while (clipper.Step()) {
            for (int row = clipper.DisplayStart; row < clipper.DisplayEnd; row++) {
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::Text("%d", row + 1);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(names.get(vertices.get(static_cast<size_t>(row))).c_str());
            }
        }
        ImGui::EndTable();
    }
}

template <class W>
std::optional<size_t> GraphPanel<W>::vertex_at(ImVec2 screen) const {
    float radius = RADIUS * camera.zoom;
    for (size_t vertex = positions.size(); vertex > 0; vertex--) {
        if (area && !area->position.get(vertex - 1)) continue;
        if (length(camera.to_screen(positions[vertex - 1]) - screen) <= radius) return vertex - 1;
    }
    return std::nullopt;
}

template <class W>
void GraphPanel<W>::handle_mouse(bool hovered) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse = io.MousePos;
    if (hovered && io.MouseWheel != 0) camera.zoom_at(mouse, io.MouseWheel);

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        auto vertex = vertex_at(mouse);
        dragging = vertex;
        if (vertex) {
            if (io.KeyCtrl || task == METRO_AREA) {
                if (source != vertex) clear_results();
                source = vertex;
            } else {
                destination = vertex;
            }
        }
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (!metro_mode && dragging) {
            positions[*dragging] = camera.to_world(mouse);
        } else if (ImGui::IsItemActive()) {
            camera.pan(io.MouseDelta);
        }
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) dragging.reset();


}

template <class W>
std::vector<std::pair<size_t, size_t>> GraphPanel<W>::highlighted_arcs() const {
    std::vector<std::pair<size_t, size_t>> arcs;
    const MutableArraySequence<size_t>* chain = nullptr;
    bool closed = false;
    MutableArraySequence<size_t> path;
    if (path_result && path_result->has_negative_cycle()) {
        chain = &path_result->negative_cycle;
        closed = true;
    } else if (path_result && destination) {
        path = path_result->path_to(*destination);
        chain = &path;
    } else if (topo_result && topo_result->has_cycle()) {
        chain = &topo_result->cycle;
        closed = true;
    }
    if (chain == nullptr || chain->get_count() == 0) return arcs;
    size_t count = chain->get_count();
    for (size_t index = 0; index + 1 < count; index++) arcs.push_back({chain->get(index), chain->get(index + 1)});
    if (closed) arcs.push_back({chain->get(count - 1), chain->get(0)});
    return arcs;
}

template <class W>
void GraphPanel<W>::draw_weights(ImDrawList* draw, const std::vector<WeightLabel>& labels, float font, float zoom) {
    const float spots[] = {0.5f, 0.38f, 0.62f, 0.28f, 0.72f};
    std::vector<std::pair<ImVec2, ImVec2>> taken; // Углы уже поставленных подписей
    for (const WeightLabel& label : labels) {
        ImVec2 half = (ImGui::GetFont()->CalcTextSizeA(font, 1e9f, 0, label.text.c_str()) + ImVec2(6, 2)) * 0.5f;
        ImVec2 delta = label.to - label.from;
        float distance = std::max(length(delta), 1.0f);
        ImVec2 normal(-delta.y / distance, delta.x / distance);
        auto center_at = [&](float spot) { return label.from + delta * spot + normal * (9.0f * zoom + label.shift); };
        ImVec2 center = center_at(spots[0]);
        for (float spot : spots) {
            ImVec2 candidate = center_at(spot);
            bool free = true;
            for (const auto& box : taken) {
                if (candidate.x + half.x > box.first.x && candidate.x - half.x < box.second.x
                    && candidate.y + half.y > box.first.y && candidate.y - half.y < box.second.y) {
                    free = false;
                    break;
                }
            }
            if (free) {
                center = candidate;
                break;
            }
        }
        taken.push_back({center - half, center + half});
        draw->AddRectFilled(center - half, center + half, CANVAS_FILL, 3.0f);
        draw_centered_text(draw, center, font, IM_COL32(170, 180, 200, 255), label.text);
    }
}

template <class W>
void GraphPanel<W>::draw_canvas() {
    ImVec2 size = ImGui::GetContentRegionAvail();
    if (size.x < 50 || size.y < 50) return;
    ImGui::InvisibleButton("##canvas", size, ImGuiButtonFlags_MouseButtonLeft | ImGuiButtonFlags_MouseButtonRight);
    bool hovered = ImGui::IsItemHovered();
    ImVec2 corner = ImGui::GetItemRectMin();
    camera.origin = corner;
    ImDrawList* draw = ImGui::GetWindowDrawList();
    draw->AddRectFilled(corner, corner + size, CANVAS_FILL, 6.0f);
    draw->PushClipRect(corner, corner + size, true);

    if (!drawable()) {
        draw_centered_text(draw, corner + size * 0.5f, ImGui::GetFontSize(), TEXT_COLOR,
                                "Граф из " + std::to_string(graph->get_vertex_count())
                                + " вершин не рисуется: результат - в таблице слева");
        draw->PopClipRect();
        return;
    }
    if (fit_pending) {
        camera.fit(positions, size, 60);
        fit_pending = false;
    }
    handle_mouse(hovered);
    if (layout_iterations > 0) {
        size_t count = positions.size();
        int steps = static_cast<int>(std::max<size_t>(1, 400000 / std::max<size_t>(1, count * count)));
        for (int step = 0; step < steps && layout_iterations > 0; step++) layout_step();
        if (layout_iterations == 0) fit_pending = true;
    }

    float zoom = camera.zoom;
    float radius = RADIUS * zoom;
    float font = ImGui::GetFontSize() * std::clamp(zoom, 0.6f, 1.4f);
    bool show_weights = zoom > (metro_mode ? 0.85f : 0.45f) && graph->get_edge_count() <= 600;
    bool arrows = graph->is_directed();
    bool tracing_path = path_result && player.step < player.total;
    std::vector<std::pair<size_t, size_t>> special;
    if (!area && !tracing_path) special = highlighted_arcs();
    auto is_special = [&](size_t from, size_t to) {
        for (const auto& arc : special) {
            if ((arc.first == from && arc.second == to) || (!arrows && arc.first == to && arc.second == from)) return true;
        }
        return false;
    };
    bool cycle_shown = (path_result && path_result->has_negative_cycle()) || (topo_result && topo_result->has_cycle());
    std::vector<WeightLabel> weights; // Рисуются после всех рёбер, чтобы линии их не перечёркивали

    for (size_t vertex = 0; !area && vertex < graph->get_vertex_count(); vertex++) {
        const auto arcs = graph->edges_from(vertex);
        ImVec2 from = camera.to_screen(positions[vertex]);
        for (const auto& arc : arcs) {
            if (!arrows && arc.to < vertex) continue;
            ImVec2 to = camera.to_screen(positions[arc.to]);
            bool on_answer = is_special(vertex, arc.to);
            if (on_answer && path_result && !cycle_shown) {
                bool forward = path_result->parent.get(arc.to) == vertex;
                size_t parent = forward ? vertex : arc.to;
                size_t child = forward ? arc.to : vertex;
                on_answer = Traits::add(path_result->distance.get(parent), arc.weight)
                            == path_result->distance.get(child);
            }
            bool on_step = !view.checked_arc && view.arc && vertex == view.arc->first && arc.to == view.arc->second && player.step < player.total;
            ImU32 color = on_step ? QUEUED_BORDER
                        : on_answer ? (cycle_shown ? ERROR_COLOR : ACCENT) : EDGE_COLOR;
            if (metro_mode && !on_step && !on_answer) {
                static constexpr ImU32 colors[] = {0, IM_COL32(234,64,61,255), IM_COL32(63,175,85,255),
                    IM_COL32(39,109,188,255), IM_COL32(72,189,229,255), IM_COL32(172,122,88,255),
                    IM_COL32(250,154,56,255), IM_COL32(165,85,183,255), IM_COL32(249,205,56,255),
                    IM_COL32(160,165,170,255), IM_COL32(163,202,77,255), IM_COL32(96,185,184,255),
                    IM_COL32(166,192,219,255)};
                auto line = metro::stations[vertex].line;
                color = line == metro::stations[arc.to].line ? colors[line] : TEXT_COLOR;
            }
            float thickness = (on_answer || on_step ? 3.0f : 1.5f) * std::clamp(zoom, 0.5f, 1.5f);
            if (arc.to == vertex) {
                draw->AddCircle(from + ImVec2(0, -radius * 1.4f), radius * 0.6f, color, 0, thickness);
                continue;
            }
            float shift = arrows ? 3.0f * zoom : 0.0f;
            draw_edge(draw, from, to, radius, radius, color, thickness, arrows, shift);
            if (show_weights) weights.push_back({from, to, shift, Traits::to_string(arc.weight)});
        }
    }
    // Проверенную дугу рисуем поверх обычных, в том числе при обратном проезде по перегону.
    if (view.checked_arc && view.arc) {
        ImVec2 from = camera.to_screen(positions[view.arc->first]);
        ImVec2 to = camera.to_screen(positions[view.arc->second]);
        ImU32 color = view.improved ? SOURCE_BORDER : ERROR_COLOR;
        float thickness = 3.5f * std::clamp(zoom, 0.5f, 1.5f);
        if (view.arc->first == view.arc->second) {
            draw->AddCircle(from + ImVec2(0, -radius * 1.4f), radius * 0.6f, color, 0, thickness);
        } else {
            draw_edge(draw, from, to, radius, radius, color, thickness, arrows, arrows ? 3.0f * zoom : 0);
        }
    }
    if (area) {
        const auto& covers = area->diagram.covers;
        for (size_t i = 0; i < covers.get_vertex_count(); ++i)
            for (const auto& edge : covers.edges_from(i))
                draw_edge(draw, camera.to_screen(positions[area->stations.get(i)]),
                          camera.to_screen(positions[area->stations.get(edge.to)]), radius, radius,
                          ACCENT, 2.0f * zoom, true, 0);
    }
    draw_weights(draw, weights, font * 0.85f, zoom);

    const auto pointed = hovered ? vertex_at(ImGui::GetIO().MousePos) : std::nullopt;
    bool has_view = !view.mark.empty();
    for (size_t vertex = 0; vertex < graph->get_vertex_count(); vertex++) {
        ImVec2 center = camera.to_screen(positions[vertex]);
        int mark = has_view ? view.mark[vertex] : 0;
        ImU32 fill = mark == 2 ? DONE_FILL : VERTEX_FILL;
        if (area) {
            auto station = area->position.get(vertex);
            if (!station) continue;
            fill = area->diagram.covers.edges_from(*station).empty() ? SOURCE_BORDER : DONE_FILL;
        }
        ImU32 border = mark == 1 ? QUEUED_BORDER : VERTEX_BORDER;
        float border_width = 1.5f;
        if (path_result && vertex == path_result->source) {
            border = SOURCE_BORDER;
            border_width = 3.0f;
        }
        if (vertex == view.current && player.step < player.total) {
            border = ACCENT;
            border_width = 3.5f;
        }
        draw->AddCircleFilled(center, radius, fill);
        draw->AddCircle(center, radius, border, 0, border_width * std::clamp(zoom, 0.5f, 1.5f));
        if (task == PATHS && vertex == source) draw->AddCircle(center, radius + 2.0f * zoom, SOURCE_BORDER, 0, 1.5f);
        if (task == PATHS && vertex == destination) draw->AddCircle(center, radius + 4.0f * zoom, IM_COL32(255, 255, 255, 160), 0, 1.5f);
        if (!metro_mode || zoom >= 0.85f || vertex == source || vertex == pointed || (task == PATHS && vertex == destination))
            draw_centered_text(draw, center, font, TEXT_COLOR, names.get(vertex));
        if ((!metro_mode || zoom >= 0.85f || vertex == pointed) && has_view && !view.note[vertex].empty()) {
            draw_centered_text(draw, center + ImVec2(0, radius + font * 0.6f), font * 0.85f, NOTE_COLOR,
                                    view.note[vertex]);
        }
    }
    draw->PopClipRect();
}

template <class W>
GraphPanel<W>::GraphPanel(Registry registry, Mode mode)
    : algorithms(std::move(registry)), graph(UnqPtr<DirectedGraph<W>>::make()), metro_mode(mode == Mode::Metro) {
    if (metro_mode) { metro_example(); return; }
    generator.vertex_count = 12;
    generator.average_degree = 2.5;
    generator.min_weight = 1;
    generator.max_weight = 9;
    generate_graph();
    message.clear();
}

template <class W>
void GraphPanel<W>::draw() {
    float scale = ImGui::GetStyle().FontScaleDpi;
    ImGui::BeginChild("##controls", ImVec2(430.0f * scale, 0), ImGuiChildFlags_Borders);
    if (metro_mode) ImGui::TextWrapped("Москва, 2015 год. Время расчётное. Пересадка — 4 мин.");
    draw_algorithm();
    show_message(message, message_is_error);
    draw_results();
    if (!metro_mode) draw_input();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("##view");
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("Щелчок — выбор станции, Ctrl + щелчок — старт, колесо — масштаб");
    ImGui::PopTextWrapPos();
    if (!metro_mode) {
        if (ImGui::SmallButton("Раскладка")) start_layout();
        ImGui::SameLine();
    }
    if (ImGui::SmallButton("Вписать")) fit_pending = true;
    ImGui::SameLine();
    ImGui::Text("%zu вершин, %zu рёбер", graph->get_vertex_count(), graph->get_edge_count());
    draw_canvas();
    ImGui::EndChild();
}
