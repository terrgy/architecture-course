#pragma once
#include <cmath>
#include <stdexcept>

namespace pos::domain {
    class Fraction {
    public:
        explicit Fraction(double value) : m_value(value) {
            if (!std::isfinite(value) || value < 0 || value > 1) {
                throw std::invalid_argument("Fraction must be finite and in [0, 1]");
            }
        }
        [[nodiscard]] double getValue() const { return m_value; }
    private:
        double m_value;
    };
}
