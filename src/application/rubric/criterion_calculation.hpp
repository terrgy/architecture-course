#pragma once
#include <optional>
#include "../../domain/total/fraction_strategy.hpp"
#include "../../domain/total/strategy_value.hpp"
#include "../../domain/rubric/criterion_weight.hpp"

namespace pos::application::rubric {
    // Construction for the criterion command's supported concrete configurations.
    // No calculation rule or aggregate decision is implemented here.
    domain::StrategyValue<domain::FractionStrategy> configureCriterionCalculation(
        const domain::FractionStrategy& current, domain::CriterionId id,
        std::optional<domain::CriterionWeight> weight);

    domain::StrategyValue<domain::FractionStrategy> calculationAfterCriterionRemoval(
        const domain::FractionStrategy& current, domain::CriterionId id);
}
