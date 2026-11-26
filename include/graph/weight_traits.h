#ifndef WEIGHT_TRAITS_H
#define WEIGHT_TRAITS_H

#include <chrono>
#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

// Что алгоритмам нужно от веса: ноль, бесконечность («недостижимо»), сложение и сравнение.
// Подходит любой арифметический тип; время - любая std::chrono::duration.
// Сложение с бесконечностью даёт бесконечность, целые не переполняются, а упираются в границу.
template <class W>
struct WeightTraits {
    static_assert(std::is_arithmetic<W>::value, "Weight must be arithmetic or std::chrono::duration");

    static W zero() { return W(); }

    static W infinity() {
        if constexpr (std::numeric_limits<W>::has_infinity) return std::numeric_limits<W>::infinity();
        else return std::numeric_limits<W>::max();
    }

    static bool is_infinite(W value) { return value == infinity(); }

    static W add(W first, W second) {
        if (is_infinite(first) || is_infinite(second)) return infinity();
        if constexpr (std::is_integral<W>::value) {
            // Насыщение: max сразу читается как бесконечность, lowest - как «очень мало»
            if (second > 0 && first > std::numeric_limits<W>::max() - second) return infinity();
            if (second < 0 && first < std::numeric_limits<W>::lowest() - second) {
                return std::numeric_limits<W>::lowest();
            }
        }
        return first + second;
    }

    static double to_double(W value) { return static_cast<double>(value); }

    static W from_double(double value) {
        if constexpr (std::is_integral<W>::value) return static_cast<W>(std::llround(value));
        else return static_cast<W>(value);
    }

    static std::string to_string(W value) {
        if (is_infinite(value)) return "inf";
        char buffer[32];
        if constexpr (std::is_integral<W>::value) {
            std::snprintf(buffer, sizeof(buffer), "%lld", static_cast<long long>(value));
        } else {
            std::snprintf(buffer, sizeof(buffer), "%g", static_cast<double>(value));
        }
        return buffer;
    }

    // Число целиком; мусор в конце, пустая строка или выход за диапазон - std::invalid_argument
    static W parse(const std::string& text) {
        std::size_t used = 0;
        W value{};
        try {
            if constexpr (std::is_integral<W>::value) {
                long long parsed = std::stoll(text, &used);
                if (parsed < std::numeric_limits<W>::lowest() || parsed > std::numeric_limits<W>::max()) {
                    throw std::out_of_range("weight");
                }
                value = static_cast<W>(parsed);
            } else {
                value = static_cast<W>(std::stod(text, &used));
            }
        } catch (const std::logic_error&) {
            throw std::invalid_argument("Bad weight: '" + text + "'");
        }
        if (used != text.size()) throw std::invalid_argument("Bad weight: '" + text + "'");
        return value;
    }
};

// Время в пути: считается в единицах duration, пишется как «ч:мм» для минут и как число иначе
template <class Rep, class Period>
struct WeightTraits<std::chrono::duration<Rep, Period>> {
    using Duration = std::chrono::duration<Rep, Period>;
    using Count = WeightTraits<Rep>;
    static constexpr bool in_minutes = std::is_same<Period, std::ratio<60>>::value;

    static Duration zero() { return Duration(Count::zero()); }
    static Duration infinity() { return Duration(Count::infinity()); }
    static bool is_infinite(Duration value) { return Count::is_infinite(value.count()); }
    static Duration add(Duration first, Duration second) {
        return Duration(Count::add(first.count(), second.count()));
    }
    static double to_double(Duration value) { return Count::to_double(value.count()); }
    static Duration from_double(double value) { return Duration(Count::from_double(value)); }

    static std::string to_string(Duration value) {
        if (!in_minutes || is_infinite(value)) {
            return Count::to_string(value.count());
        }
        long long minutes = static_cast<long long>(value.count());
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%s%lld:%02lld", minutes < 0 ? "-" : "",
                      std::llabs(minutes) / 60, std::llabs(minutes) % 60);
        return buffer;
    }

    // «ч:мм» (только для минут) или просто число единиц
    static Duration parse(const std::string& text) {
        std::size_t colon = text.find(':');
        if (colon == std::string::npos || !in_minutes) return Duration(Count::parse(text));

        bool negative = !text.empty() && text[0] == '-';
        Rep hours = Count::parse(text.substr(negative ? 1 : 0, colon - (negative ? 1 : 0)));
        Rep minutes = Count::parse(text.substr(colon + 1));
        if (hours < 0 || minutes < 0 || minutes >= 60 || text.size() - colon != 3) {
            throw std::invalid_argument("Bad time: '" + text + "'");
        }
        Rep total = hours * 60 + minutes;
        return Duration(negative ? -total : total);
    }
};

#endif
