#include "gui/graph_panel.h"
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
    path_trace = Trace<W>();
    topo_trace = Trace<Label>();
    player.reset(0);
    view = StepView();
}

template <class W>
UnqPtr<Graph<std::string, W>> GraphPanel<W>::empty_graph(bool is_directed) const {
    if (is_directed) return UnqPtr<DirectedGraph<Label, W>>::make();
    return UnqPtr<UndirectedGraph<Label, W>>::make();
}

template <class W>
const DirectedGraph<std::string, W>& GraphPanel<W>::as_directed() const {
    if (!graph->is_directed()) throw std::invalid_argument("Топосортировка - только для ориентированного графа");
    return static_cast<const DirectedGraph<Label, W>&>(*graph);
}

template <class W>
void GraphPanel<W>::replace_graph(UnqPtr<Graph<Label, W>> next, bool grid) {
    graph = std::move(next);
    source = graph->get_vertex_count() ? 0 : NO_VERTEX;
    destination = graph->get_vertex_count() ? graph->get_vertex_count() - 1 : NO_VERTEX;
    clear_results();
    size_t count = graph->get_vertex_count();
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
    if (graph->get_edge_count() <= TEXT_LIMIT) text = format_graph(*graph);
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
        for (const auto& arc : graph->outgoing_edges(vertex)) {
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
        generator.topology = static_cast<Topology>(topology);
        generator.vertex_count = static_cast<size_t>(vertex_count);
        UnqPtr<Graph<Label, W>> next = empty_graph(directed);
        generate(*next, generator);
        replace_graph(std::move(next), generator.topology == Topology::Grid);
        say("Сгенерировано: " + std::to_string(graph->get_vertex_count()) + " вершин, "
            + std::to_string(graph->get_edge_count()) + " рёбер", false);
    } catch (const std::exception& error) {
        say(std::string("Ошибка генерации: ") + error.what(), true);
    }
}

template <class W>
void GraphPanel<W>::apply_text() {
    try {
        UnqPtr<Graph<Label, W>> next = empty_graph(directed);
        parse_graph(text, *next);
        std::map<Label, ImVec2> old_positions;
        for (size_t vertex = 0; vertex < positions.size(); vertex++) {
            old_positions[graph->get_label(vertex)] = positions[vertex];
        }
        auto keep_station = [&](size_t station) {
            return station == NO_VERTEX ? NO_VERTEX : next->find_vertex(graph->get_label(station)).value_or(NO_VERTEX);
        };
        size_t next_source = keep_station(source);
        size_t next_destination = keep_station(destination);
        replace_graph(std::move(next), false);
        if (next_source != NO_VERTEX) source = next_source;
        if (next_destination != NO_VERTEX) destination = next_destination;
        // Вершины, что были и раньше, остаются на своих местах
        bool all_known = true;
        for (size_t vertex = 0; vertex < graph->get_vertex_count(); vertex++) {
            auto found = old_positions.find(graph->get_label(vertex));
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
std::string GraphPanel<W>::free_label() const {
    for (size_t number = graph->get_vertex_count();; number++) {
        Label label = std::to_string(number);
        if (!graph->find_vertex(label)) return label;
    }
}

template <class W>
void GraphPanel<W>::after_edit() {
    clear_results();
    if (graph->get_edge_count() <= TEXT_LIMIT) text = format_graph(*graph);
}

template <class W>
void GraphPanel<W>::run() {
    clear_results();
    try {
        using Clock = std::chrono::steady_clock;
        bool record = drawable();
        if (task != TOPO) {
            if (source == NO_VERTEX) throw std::invalid_argument("Выберите стартовую вершину щелчком");
            const auto& algorithm = Registry::paths[path_algorithm];
            auto start = Clock::now();
            path_result = algorithm.run(*graph, source, nullptr);
            if (task == METRO_AREA) {
                area = metro_order(*graph, *path_result, W(15));
                elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
                queue_arity = 0;
                say("", false);
                return;
            }
            elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            queue_arity = algorithm.queue_arity;
            if (record) algorithm.run(*graph, source, &path_trace); // Второй прогон - только ради журнала
            player.reset(path_trace.get_count());
            if (queue_arity > 0) player.step = 0;
            say(path_result->has_negative_cycle() ? "Найден отрицательный цикл: расстояния не определены"
                                                  : "Щёлкните вершину, чтобы увидеть путь до неё", false);
        } else {
            const DirectedGraph<Label, W>& directed_graph = as_directed();
            const auto& algorithm = Registry::topo_sorts[topo_algorithm];
            auto start = Clock::now();
            topo_result = algorithm.run(directed_graph, nullptr);
            elapsed_ms = std::chrono::duration<double, std::milli>(Clock::now() - start).count();
            queue_arity = algorithm.queue_arity;
            if (record) algorithm.run(directed_graph, &topo_trace);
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
            const TraceStep<W>& step = path_trace.get(index);
            view.arc_from = NO_VERTEX;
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
                        view.comparison = graph->get_label(step.vertex) + " → " + graph->get_label(step.target)
                            + ": " + view.note[step.vertex] + " + " + Traits::to_string(*step.edge_weight)
                            + " = " + Traits::to_string(step.priority) + ". Было: " + view.note[step.target]
                            + (view.improved ? ". Обновляем." : ". Оставляем прежнее.");
                    }
                    if (step.kind == StepKind::Relax) view.note[step.target] = Traits::to_string(step.priority);
                    view.current = step.vertex;
                    view.arc_from = step.vertex;
                    view.arc_to = step.target;
                    break;
                default:
                    break;
            }
        }
        if (queue) {
            for (size_t index = 0; index < queue->get_count(); index++) {
                view.queue.push_back({graph->get_label(queue->peek(index)), Traits::to_string(queue->peek_priority(index))});
            }
        }
    } else if (topo_result) {
        std::vector<size_t> in_degree(count, 0);
        for (size_t vertex = 0; vertex < count; vertex++) {
            for (const auto& arc : graph->outgoing_edges(vertex)) in_degree[arc.to]++;
        }
        if (queue_arity > 0) {
            for (size_t vertex = 0; vertex < count; vertex++) view.note[vertex] = "вх " + std::to_string(in_degree[vertex]);
        }
        std::optional<PriorityQueue<size_t, Label>> queue;
        if (queue_arity > 0) queue.emplace(queue_arity);
        size_t finished = 0;
        for (size_t index = 0; index < player.step; index++) {
            const TraceStep<Label>& step = topo_trace.get(index);
            view.arc_from = NO_VERTEX;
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
                case StepKind::Done:
                    view.mark[step.vertex] = 2;
                    view.current = step.vertex;
                    // Кан выдаёт вершины сразу в ответ, обход - в порядке выхода (ответ - наоборот)
                    view.note[step.vertex] = (queue_arity > 0 ? "#" : "выход ") + std::to_string(++finished);
                    break;
                case StepKind::Relax:
                    in_degree[step.target]--;
                    view.note[step.target] = "вх " + std::to_string(in_degree[step.target]);
                    view.arc_from = step.vertex;
                    view.arc_to = step.target;
                    break;
                default:
                    break;
            }
        }
        if (queue) {
            for (size_t index = 0; index < queue->get_count(); index++) {
                view.queue.push_back({graph->get_label(queue->peek(index)), queue->peek_priority(index)});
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
    struct Station { const char* name; ImVec2 position; };
    const Station stations[] = {
        {"Вокзал", {0, 200}}, {"Депо", {70, 95}}, {"Сосны", {90, -30}},
        {"Арка", {175, 120}}, {"Рынок", {210, 265}}, {"Музей", {255, 35}},
        {"Мост", {330, 165}}, {"Сад", {365, -55}}, {"Верфь", {420, 265}},
        {"Озеро", {470, 65}}, {"Док", {530, 180}}, {"Маяк", {570, 345}},
        {"Порт", {660, 205}}, {"Мыс", {625, -10}}
    };
    struct Link { size_t from, to; int minutes; };
    const Link links[] = {
        {0,1,4}, {0,3,10}, {0,4,7}, {1,2,5}, {1,3,2}, {2,5,6},
        {3,4,3}, {3,5,4}, {3,6,8}, {4,6,4}, {4,8,9}, {5,6,2},
        {5,7,3}, {6,8,3}, {6,9,4}, {7,9,6}, {8,10,2}, {8,11,5},
        {9,10,3}, {9,13,4}, {10,12,6}, {11,12,2}
    };
    for (const auto& station : stations) metro->add_vertex(station.name);
    for (const auto& link : links) metro->add_edge(link.from, link.to, W(link.minutes));

    replace_graph(std::move(metro), true);
    for (size_t i = 0; i < positions.size(); ++i) positions[i] = stations[i].position;
    layout_iterations = 0;
    task = PATHS;
    source = *graph->find_vertex("Вокзал");
    destination = *graph->find_vertex("Порт");
    say("Время проезда указано на перегонах.", false);
}

template <class W>
void GraphPanel<W>::draw_input() {
    if (ImGui::Checkbox("Ориентированный", &directed) && graph->is_directed() != directed) {
        // Тот же список рёбер в граф другого вида
        std::string saved = text;
        text = format_graph(*graph);
        apply_text();
        if (message_is_error) text = saved;
    }

    if (ImGui::CollapsingHeader("Генератор", ImGuiTreeNodeFlags_DefaultOpen)) {
        const char* preview = topology_name(static_cast<Topology>(topology));
        if (ImGui::BeginCombo("топология", preview)) {
            for (int index = 0; index < TOPOLOGY_COUNT; index++) {
                if (ImGui::Selectable(topology_name(static_cast<Topology>(index)), index == topology)) topology = index;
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
        if (ImGui::Button("Восстановить из графа")) text = format_graph(*graph);
        ImGui::SetNextItemWidth(-160.0f * ImGui::GetStyle().FontScaleDpi);
        input_line("##export_path", file_path);
        ImGui::SameLine();
        if (ImGui::Button("Сохранить граф")) {
            try {
                write_file(file_path, format_graph(*graph));
                say("Сохранено: " + file_path, false);
            } catch (const std::exception& error) {
                say(error.what(), true);
            }
        }
        ImGui::SetNextItemWidth(120);
        input_line("вес нового ребра", new_edge_weight);
    }
}

template <class W>
bool GraphPanel<W>::choose_station(const char* label, size_t& station) {
    const char* preview = station == NO_VERTEX ? "Выберите вершину" : graph->get_label(station).c_str();
    if (!ImGui::BeginCombo(label, preview)) return false;
    bool changed = false;
    ImGuiListClipper rows;
    rows.Begin(static_cast<int>(graph->get_vertex_count()));
    if (station != NO_VERTEX) rows.IncludeItemByIndex(static_cast<int>(station));
    while (rows.Step()) {
        for (int row = rows.DisplayStart; row < rows.DisplayEnd; ++row) {
            size_t vertex = static_cast<size_t>(row);
            if (ImGui::Selectable(graph->get_label(vertex).c_str(), vertex == station) && vertex != station) {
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

    if (ImGui::Button("Пример: метро")) metro_example();
    int previous_task = task;
    ImGui::RadioButton("Кратчайшие пути", &task, PATHS);
    ImGui::SameLine();
    ImGui::BeginDisabled(!graph->is_directed());
    ImGui::RadioButton("Топосортировка", &task, TOPO);
    ImGui::EndDisabled();
    ImGui::RadioButton("Куда за 15 минут?", &task, METRO_AREA);
    if (!graph->is_directed() && task == TOPO) task = PATHS;
    if (task != previous_task) clear_results();

    if (task != TOPO) {
        const char* preview = Registry::paths[path_algorithm].name;
        if (ImGui::BeginCombo("Метод поиска", preview)) {
            for (size_t index = 0; index < Registry::path_count; index++) {
                if (ImGui::Selectable(Registry::paths[index].name, static_cast<int>(index) == path_algorithm)) {
                    clear_results();
                    path_algorithm = static_cast<int>(index);
                }
            }
            ImGui::EndCombo();
        }
        if (choose_station("Откуда", source)) clear_results();
        if (task == PATHS) choose_station("Куда", destination);
    } else {
        const char* preview = Registry::topo_sorts[topo_algorithm].name;
        if (ImGui::BeginCombo("##topo_algorithm", preview)) {
            for (size_t index = 0; index < Registry::topo_count; index++) {
                if (ImGui::Selectable(Registry::topo_sorts[index].name, static_cast<int>(index) == topo_algorithm)) {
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
    if (path_result && queue_arity > 0 && player.step < player.total) return;
    if (!ImGui::CollapsingHeader("Результат", ImGuiTreeNodeFlags_DefaultOpen)) return;
    ImGuiTableFlags flags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY;

    if (area) {
        ImGui::TextWrapped("Доступно за 15 минут: %zu станций, кроме старта. Стрелки показывают связи диаграммы Хассе.", area->covers.get_vertex_count() - 1);
        for (size_t i = 0; i < area->covers.get_vertex_count(); ++i) {
            size_t v = area->covers.get_label(i);
            ImGui::BulletText("%s — %g мин%s", graph->get_label(v).c_str(),
                              Traits::to_double(path_result->distance.get(v)),
                              area->covers.outgoing_edges(i).empty() ? " (максимальная)" : "");
        }
        return;
    }
    if (path_result) {
        if (path_result->has_negative_cycle()) {
            std::string cycle;
            for (size_t index = 0; index < path_result->negative_cycle.get_count(); index++) {
                cycle += graph->get_label(path_result->negative_cycle.get(index)) + " → ";
            }
            cycle += graph->get_label(path_result->negative_cycle.get(0));
            show_message("Отрицательный цикл: " + cycle, true);
            return;
        }
        if (destination != NO_VERTEX && path_result->is_reachable(destination)) {
            MutableArraySequence<size_t> path = path_result->path_to(destination);
            std::string line;
            for (size_t index = 0; index < path.get_count(); index++) {
                line += (index ? " → " : "") + graph->get_label(path.get(index));
            }
            ImGui::TextWrapped("Путь: %s, длина %s", line.c_str(),
                               Traits::to_string(path_result->distance.get(destination)).c_str());
        }
        if (destination != NO_VERTEX && !path_result->is_reachable(destination))
            ImGui::TextWrapped("До станции %s пути нет", graph->get_label(destination).c_str());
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
                size_t parent = path_result->parent.get(vertex);
                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(graph->get_label(vertex).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(Traits::to_string(path_result->distance.get(vertex)).c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(parent == NO_VERTEX ? "-" : graph->get_label(parent).c_str());
            }
        }
        ImGui::EndTable();
    } else {
        const MutableArraySequence<size_t>& vertices = topo_result->has_cycle() ? topo_result->cycle : topo_result->order;
        if (topo_result->has_cycle()) {
            std::string cycle;
            for (size_t index = 0; index < vertices.get_count(); index++) cycle += graph->get_label(vertices.get(index)) + " → ";
            show_message("Цикл: " + cycle + graph->get_label(vertices.get(0)), true);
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
                ImGui::TextUnformatted(graph->get_label(vertices.get(static_cast<size_t>(row))).c_str());
            }
        }
        ImGui::EndTable();
    }
}

template <class W>
size_t GraphPanel<W>::vertex_at(ImVec2 screen) const {
    float radius = RADIUS * camera.zoom;
    for (size_t vertex = positions.size(); vertex > 0; vertex--) {
        if (area && !area->covers.find_vertex(vertex - 1)) continue;
        if (length(camera.to_screen(positions[vertex - 1]) - screen) <= radius) return vertex - 1;
    }
    return NO_VERTEX;
}

template <class W>
void GraphPanel<W>::handle_mouse(bool hovered) {
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 mouse = io.MousePos;
    if (hovered && io.MouseWheel != 0) camera.zoom_at(mouse, io.MouseWheel);

    if (hovered && ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left) && vertex_at(mouse) == NO_VERTEX) {
        Label label = free_label();
        graph->add_vertex(label);
        positions.push_back(camera.to_world(mouse));
        after_edit();
        return;
    }
    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
        size_t vertex = vertex_at(mouse);
        dragging = vertex;
        if (vertex != NO_VERTEX) {
            if (io.KeyCtrl || task == METRO_AREA) {
                if (source != vertex) clear_results();
                source = vertex;
            } else {
                destination = vertex;
            }
        }
    }
    if (ImGui::IsMouseDragging(ImGuiMouseButton_Left)) {
        if (dragging != NO_VERTEX) {
            positions[dragging] = camera.to_world(mouse);
        } else if (hovered || ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            camera.pan(io.MouseDelta);
        }
    }
    if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) dragging = NO_VERTEX;

    if (hovered && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) edge_start = vertex_at(mouse);
    if (edge_start != NO_VERTEX && ImGui::IsMouseReleased(ImGuiMouseButton_Right)) {
        size_t end = vertex_at(mouse);
        if (end != NO_VERTEX) {
            try {
                graph->add_edge(edge_start, end, Traits::parse(new_edge_weight));
                after_edit();
            } catch (const std::exception& error) {
                say(std::string("Ребро не добавлено: ") + error.what(), true);
            }
        }
        edge_start = NO_VERTEX;
    }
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
    } else if (path_result && destination != NO_VERTEX) {
        path = path_result->path_to(destination);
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
    bool show_weights = zoom > 0.45f && graph->get_edge_count() <= 600;
    bool arrows = graph->is_directed();
    bool tracing_path = path_result && queue_arity > 0 && player.step < player.total;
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
        const auto arcs = graph->outgoing_edges(vertex);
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
            bool on_step = !view.checked_arc && vertex == view.arc_from && arc.to == view.arc_to && player.step < player.total;
            ImU32 color = on_step ? QUEUED_BORDER
                        : on_answer ? (cycle_shown ? ERROR_COLOR : ACCENT) : EDGE_COLOR;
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
    if (view.checked_arc) {
        ImVec2 from = camera.to_screen(positions[view.arc_from]);
        ImVec2 to = camera.to_screen(positions[view.arc_to]);
        ImU32 color = view.improved ? SOURCE_BORDER : ERROR_COLOR;
        float thickness = 3.5f * std::clamp(zoom, 0.5f, 1.5f);
        if (view.arc_from == view.arc_to) {
            draw->AddCircle(from + ImVec2(0, -radius * 1.4f), radius * 0.6f, color, 0, thickness);
        } else {
            draw_edge(draw, from, to, radius, radius, color, thickness, arrows, arrows ? 3.0f * zoom : 0);
        }
    }
    if (area) {
        const auto& covers = area->covers;
        for (size_t i = 0; i < covers.get_vertex_count(); ++i)
            for (const auto& edge : covers.outgoing_edges(i))
                draw_edge(draw, camera.to_screen(positions[covers.get_label(i)]),
                          camera.to_screen(positions[covers.get_label(edge.to)]), radius, radius,
                          ACCENT, 2.0f * zoom, true, 0);
    }
    draw_weights(draw, weights, font * 0.85f, zoom);

    if (edge_start != NO_VERTEX) {
        draw->AddLine(camera.to_screen(positions[edge_start]), ImGui::GetIO().MousePos, ACCENT, 2.0f);
    }

    bool has_view = !view.mark.empty();
    for (size_t vertex = 0; vertex < graph->get_vertex_count(); vertex++) {
        ImVec2 center = camera.to_screen(positions[vertex]);
        int mark = has_view ? view.mark[vertex] : 0;
        ImU32 fill = mark == 2 ? DONE_FILL : VERTEX_FILL;
        if (area) {
            auto station = area->covers.find_vertex(vertex);
            if (!station) continue;
            fill = area->covers.outgoing_edges(*station).empty() ? SOURCE_BORDER : DONE_FILL;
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
        draw_centered_text(draw, center, font, TEXT_COLOR, graph->get_label(vertex));
        if (has_view && !view.note[vertex].empty()) {
            draw_centered_text(draw, center + ImVec2(0, radius + font * 0.6f), font * 0.85f, NOTE_COLOR,
                                    view.note[vertex]);
        }
    }
    draw->PopClipRect();
}

template <class W>
GraphPanel<W>::GraphPanel() : graph(UnqPtr<DirectedGraph<Label, W>>::make()) {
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
    draw_algorithm();
    show_message(message, message_is_error);
    draw_results();
    draw_input();
    ImGui::EndChild();

    ImGui::SameLine();
    ImGui::BeginChild("##view");
    ImGui::PushTextWrapPos(0);
    ImGui::TextDisabled("Щелчок — финиш, Ctrl + щелчок — старт, перетаскивание — двигать, двойной щелчок — вершина, "
                        "правая кнопка от вершины к вершине - ребро, колесо - масштаб");
    ImGui::PopTextWrapPos();
    if (ImGui::SmallButton("Раскладка")) start_layout();
    ImGui::SameLine();
    if (ImGui::SmallButton("Вписать")) fit_pending = true;
    ImGui::SameLine();
    ImGui::Text("%zu вершин, %zu рёбер", graph->get_vertex_count(), graph->get_edge_count());
    draw_canvas();
    ImGui::EndChild();
}
