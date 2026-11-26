#pragma once

#include <cstddef>

namespace metro {
    struct Station { const char* name; float x, y; };
    inline constexpr Station stations[] = {
        {"Вокзал", 0, 200}, {"Депо", 70, 95}, {"Сосны", 90, -30},
        {"Арка", 175, 120}, {"Рынок", 210, 265}, {"Музей", 255, 35},
        {"Мост", 330, 165}, {"Сад", 365, -55}, {"Верфь", 420, 265},
        {"Озеро", 470, 65}, {"Док", 530, 180}, {"Маяк", 570, 345},
        {"Порт", 660, 205}, {"Мыс", 625, -10}
    };
    struct Link { std::size_t from, to; int minutes; };
    inline constexpr Link links[] = {
        {0,1,4}, {0,3,10}, {0,4,7}, {1,2,5}, {1,3,2}, {2,5,6},
        {3,4,3}, {3,5,4}, {3,6,8}, {4,6,4}, {4,8,9}, {5,6,2},
        {5,7,3}, {6,8,3}, {6,9,4}, {7,9,6}, {8,10,2}, {8,11,5},
        {9,10,3}, {9,13,4}, {10,12,6}, {11,12,2}
    };
    template <class G>
    void populate(G& graph) {
        for (const auto& station : stations) graph.add_vertex(station.name);
        for (const auto& link : links) graph.add_edge(link.from, link.to, typename G::Weight(link.minutes));
    }
}
