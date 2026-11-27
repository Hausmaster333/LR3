#ifndef WEIGHT_TRAITS_H
#define WEIGHT_TRAITS_H

#include <cmath>
#include <cstdio>
#include <limits>
#include <stdexcept>
#include <string>
#include <type_traits>

template <class W>
struct WeightTraits {
    static_assert(std::is_arithmetic<W>::value, "Provide WeightTraits for this weight type");

    static W zero() { return W(); }

    static W infinity() {
        if constexpr (std::numeric_limits<W>::has_infinity) return std::numeric_limits<W>::infinity();
        else return std::numeric_limits<W>::max();
    }

    static bool is_infinite(W value) { return value == infinity(); }

    static W add(W first, W second) {
        if (is_infinite(first) || is_infinite(second)) return infinity();
        if constexpr (std::is_integral<W>::value) {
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

#endif
