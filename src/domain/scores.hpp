#pragma once

#include <cmath>
#include <stdexcept>

namespace pos::domain {
    class MaxTotalScore {
    public:
        explicit MaxTotalScore(double value) : value(value) {
            if (value <= 0) {
                throw std::invalid_argument("Max total score must be positive");
            }
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Max total score must be finite");
            }
        }

        MaxTotalScore(const MaxTotalScore&) = default;
        MaxTotalScore& operator=(const MaxTotalScore&) = default;

        [[nodiscard]] double getValue() const {
            return value;
        }

    private:
        double value;
    };

    class MaxCriterionScore {
    public:
        explicit MaxCriterionScore(double value) : value(value) {
            if (value <= 0) {
                throw std::invalid_argument("Max criterion score must be positive");
            }
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Max criterion score must be finite");
            }
        }

        MaxCriterionScore(const MaxCriterionScore&) = default;
        MaxCriterionScore& operator=(const MaxCriterionScore&) = default;

        [[nodiscard]] double getValue() const {
            return value;
        }

    private:
        double value;
    };

    class EvaluationScore {
    public:
        explicit EvaluationScore(double value) : value(value) {
            if (value < 0) {
                throw std::invalid_argument("Score must be non-negative");
            }
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Score must be finite");
            }
        }

        EvaluationScore(const EvaluationScore&) = default;
        EvaluationScore& operator=(const EvaluationScore&) = default;

        [[nodiscard]] double getValue() const {
            return value;
        }

    private:
        double value;
    };
}
