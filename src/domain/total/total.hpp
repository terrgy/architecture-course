#pragma once
#include <cmath>
#include <stdexcept>

#include "../scores.hpp"

namespace pos::domain {
    class TotalScore {
    public:
        explicit TotalScore(double value) : value(value) {
            if (value < 0) {
                throw std::invalid_argument("Total score must be non-negative");
            }
            if (!std::isfinite(value)) {
                throw std::invalid_argument("Total score must be finite");
            }
        }

        TotalScore(const TotalScore&) = default;
        TotalScore& operator=(const TotalScore&) = default;

        [[nodiscard]] double getValue() const {
            return value;
        }

    private:
        double value;
    };

    class Total {
    public:
        explicit Total(TotalScore score, MaxTotalScore max_total_score)
            : m_score(score), max_total_score(max_total_score) {
            if (score.getValue() > max_total_score.getValue()) {
                throw std::invalid_argument("Total score exceeds maximum total score");
            }
        }

        Total(const Total&) = default;
        Total& operator=(const Total&) = default;

        [[nodiscard]] TotalScore getScore() const {
            return m_score;
        }

        [[nodiscard]] MaxTotalScore getMaxTotalScore() const {
            return max_total_score;
        }
    private:
        TotalScore m_score;
        MaxTotalScore max_total_score;
    };
}
