#pragma once
#include <memory>
#include <span>
#include "fraction.hpp"
#include "../rubric/criterion.hpp"

namespace pos::domain {
    class Rubric;
    class StudentAssessment;

    class FractionStrategy {
    public:
        virtual ~FractionStrategy() = default;
        // Calculates a nonempty rubric; missing evaluations contribute zero.
        [[nodiscard]] virtual Fraction calculate(
            const Rubric& rubric, const StudentAssessment& assessment) const = 0;
        // Throws if this configured strategy cannot be used with these criteria.
        virtual void validateFor(std::span<const Criterion> criteria) const = 0;
        [[nodiscard]] virtual std::unique_ptr<FractionStrategy> clone() const = 0;
    };
}
