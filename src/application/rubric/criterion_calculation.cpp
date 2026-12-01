#include "criterion_calculation.hpp"
#include "../../domain/total/weighted_average_strategy.hpp"
#include "../../domain/total/equal_average_strategy.hpp"

namespace pos::application::rubric {
    domain::StrategyValue<domain::FractionStrategy> configureCriterionCalculation(
        const domain::FractionStrategy& current, domain::CriterionId id,
        std::optional<domain::CriterionWeight> weight) {
        if (const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&current)) {
            if (!weight) throw std::invalid_argument("Weighted average requires a criterion weight");
            auto weights = weighted->weights();
            weights.insert_or_assign(id, *weight);
            return domain::StrategyValue<domain::FractionStrategy>{
                std::make_unique<domain::WeightedAverageStrategy>(std::move(weights))};
        }
        if (dynamic_cast<const domain::EqualAverageStrategy*>(&current)) {
            if (weight) throw std::invalid_argument("Equal average has no criterion weights");
            return domain::StrategyValue<domain::FractionStrategy>{current.clone()};
        }
        throw std::invalid_argument("Unsupported criterion calculation configuration");
    }

    domain::StrategyValue<domain::FractionStrategy> calculationAfterCriterionRemoval(
        const domain::FractionStrategy& current, domain::CriterionId id) {
        if (const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&current)) {
            auto weights = weighted->weights();
            weights.erase(id);
            return domain::StrategyValue<domain::FractionStrategy>{
                std::make_unique<domain::WeightedAverageStrategy>(std::move(weights))};
        }
        if (dynamic_cast<const domain::EqualAverageStrategy*>(&current)) {
            return domain::StrategyValue<domain::FractionStrategy>{current.clone()};
        }
        throw std::invalid_argument("Unsupported criterion calculation configuration");
    }
}
