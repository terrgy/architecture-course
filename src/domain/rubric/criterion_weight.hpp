#pragma once

#include <cmath>
#include <stdexcept>

namespace pos::domain {
    class CriterionWeight {
    public:
        explicit CriterionWeight(double value) : value(value) {
            if (value <= 0) {
                throw std::invalid_argument("Weight must be positive");
            }
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Weight must be finite");
            }
        }

        CriterionWeight(const CriterionWeight&) = default;
        CriterionWeight& operator=(const CriterionWeight&) = default;

        [[nodiscard]] double getValue() const {
            return value;
        }

    private:
        double value;
    };
}
