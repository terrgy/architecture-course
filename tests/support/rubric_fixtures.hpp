#pragma once
#include "rubric/rubric.hpp"
#include "total/weighted_average_strategy.hpp"
#include "total/equal_average_strategy.hpp"
#include "total/continuous_points_scale.hpp"
#include "total/rounded_points_scale.hpp"
#include "total/integer_mark_scale.hpp"

namespace pos::test_support {
    using namespace domain;

    inline StrategyValue<FractionStrategy> weighted(WeightedAverageStrategy::Weights weights = {}) {
        return StrategyValue<FractionStrategy>{std::make_unique<WeightedAverageStrategy>(std::move(weights))};
    }
    inline StrategyValue<FractionStrategy> equal() {
        return StrategyValue<FractionStrategy>{std::make_unique<EqualAverageStrategy>()};
    }
    inline StrategyValue<GradingScale> continuous(MaxTotalScore maximum) {
        return StrategyValue<GradingScale>{std::make_unique<ContinuousPointsScale>(maximum)};
    }
    inline StrategyValue<GradingScale> integer(MaxTotalScore maximum, TotalScore minimum, RoundingMode rounding) {
        return StrategyValue<GradingScale>{std::make_unique<IntegerMarkScale>(maximum, minimum, rounding)};
    }
    inline Rubric weightedRubric(RubricId id, const Name& name, MaxTotalScore maximum) {
        return Rubric{id, name, weighted(), continuous(maximum)};
    }
    inline const WeightedAverageStrategy::Weights& weights(const Rubric& rubric) {
        return dynamic_cast<const WeightedAverageStrategy&>(rubric.fractionStrategy()).weights();
    }
    // Test setup helpers construct complete policies; they do not extend the domain API.
    inline void addWeightedCriterion(Rubric& rubric, CriterionId id, const Name& name,
                                     MaxCriterionScore maximum, CriterionWeight weight) {
        auto replacement = weights(rubric);
        replacement.insert_or_assign(id, weight);
        rubric.addCriterion(Criterion{id, name, maximum}, weighted(std::move(replacement)));
    }
    inline StrategyValue<FractionStrategy> weightsAfterRemoval(const Rubric& rubric, CriterionId id) {
        auto replacement = weights(rubric);
        replacement.erase(id);
        return weighted(std::move(replacement));
    }
}
