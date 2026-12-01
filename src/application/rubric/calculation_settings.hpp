#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>
#include "../../domain/total/fraction_strategy.hpp"
#include "../../domain/total/total_scale.hpp"
#include "../../domain/total/strategy_value.hpp"

namespace pos::application::rubric {
    struct CriterionWeightInput {
        std::uint64_t criterion_id;
        double weight;
    };
    struct FractionSettings {
        std::string method = "weighted";
        std::vector<CriterionWeightInput> weights;
    };
    struct ScaleSettings {
        std::string method = "continuous";
        double maximum;
        std::optional<double> minimum;
        std::optional<std::string> rounding;
    };

    domain::StrategyValue<domain::FractionStrategy> makeFractionStrategy(const FractionSettings& settings);
    domain::StrategyValue<domain::TotalScale> makeTotalScale(const ScaleSettings& settings);
    FractionSettings toSettings(const domain::FractionStrategy& strategy);
    ScaleSettings toSettings(const domain::TotalScale& scale);
}
