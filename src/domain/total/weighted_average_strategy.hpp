#pragma once
#include <map>
#include "fraction_strategy.hpp"
#include "../rubric/criterion_weight.hpp"

namespace pos::domain {
    class WeightedAverageStrategy final : public FractionStrategy {
    public:
        using Weights = std::map<CriterionId, CriterionWeight>;
        explicit WeightedAverageStrategy(Weights weights);
        [[nodiscard]] const Weights& weights() const { return m_weights; }
        Fraction calculate(const Rubric&, const StudentAssessment&) const override;
        void validateFor(std::span<const Criterion> criteria) const override;
        std::unique_ptr<FractionStrategy> clone() const override;
    private:
        Weights m_weights;
    };
}
