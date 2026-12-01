#pragma once
#include "fraction_strategy.hpp"

namespace pos::domain {
    class EqualAverageStrategy final : public FractionStrategy {
    public:
        Fraction calculate(const Rubric&, const StudentAssessment&) const override;
        // No criterion-specific configuration to reconcile.
        void validateFor(std::span<const Criterion>) const override {}
        std::unique_ptr<FractionStrategy> clone() const override;
    };
}
