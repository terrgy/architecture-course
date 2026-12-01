#include "calculation_settings.hpp"
#include "../../domain/total/weighted_average_strategy.hpp"
#include "../../domain/total/equal_average_strategy.hpp"
#include "../../domain/total/continuous_points_scale.hpp"
#include "../../domain/total/rounded_points_scale.hpp"
#include "../../domain/total/integer_mark_scale.hpp"

namespace pos::application::rubric {
    namespace {
        domain::RoundingMode parseRounding(const std::string& value) {
            if (value == "floor") return domain::RoundingMode::Floor;
            if (value == "ceil") return domain::RoundingMode::Ceil;
            if (value == "nearest") return domain::RoundingMode::Nearest;
            throw std::invalid_argument("Rounding must be floor, ceil or nearest");
        }
        std::string roundingName(domain::RoundingMode mode) {
            switch (mode) {
                case domain::RoundingMode::Floor: return "floor";
                case domain::RoundingMode::Ceil: return "ceil";
                case domain::RoundingMode::Nearest: return "nearest";
            }
            throw std::invalid_argument("Unknown rounding mode");
        }
    }

    domain::StrategyValue<domain::FractionStrategy> makeFractionStrategy(const FractionSettings& settings) {
        if (settings.method == "equal") {
            if (!settings.weights.empty()) throw std::invalid_argument("Equal average has no criterion weights");
            return domain::StrategyValue<domain::FractionStrategy>{std::make_unique<domain::EqualAverageStrategy>()};
        }
        if (settings.method != "weighted") throw std::invalid_argument("Fraction method must be weighted or equal");
        domain::WeightedAverageStrategy::Weights weights;
        for (const auto& weight : settings.weights) {
            if (!weights.emplace(domain::CriterionId{weight.criterion_id}, domain::CriterionWeight{weight.weight}).second)
                throw std::invalid_argument("Duplicate criterion weight");
        }
        return domain::StrategyValue<domain::FractionStrategy>{std::make_unique<domain::WeightedAverageStrategy>(std::move(weights))};
    }

    domain::StrategyValue<domain::GradingScale> makeGradingScale(const ScaleSettings& settings) {
        const domain::MaxTotalScore maximum{settings.maximum};
        if (settings.method == "continuous") {
            if (settings.minimum || settings.rounding) throw std::invalid_argument("Invalid grading scale configuration");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::ContinuousPointsScale>(maximum)};
        }
        const auto rounding = parseRounding(settings.rounding.value_or("nearest"));
        if (settings.method == "rounded") {
            if (settings.minimum) throw std::invalid_argument("Invalid grading scale configuration");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::RoundedPointsScale>(maximum, rounding)};
        }
        if (settings.method == "integer") {
            if (!settings.minimum) throw std::invalid_argument("Invalid grading scale configuration");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::IntegerMarkScale>(
                maximum, domain::TotalScore{*settings.minimum}, rounding)};
        }
        throw std::invalid_argument("Scale must be continuous, rounded or integer");
    }

    FractionSettings toSettings(const domain::FractionStrategy& strategy) {
        if (const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&strategy)) {
            FractionSettings result{"weighted", {}};
            for (const auto& [id, weight] : weighted->weights()) result.weights.push_back({id.value, weight.getValue()});
            return result;
        }
        if (dynamic_cast<const domain::EqualAverageStrategy*>(&strategy)) return {"equal", {}};
        throw std::invalid_argument("Unsupported fraction strategy configuration");
    }

    ScaleSettings toSettings(const domain::GradingScale& scale) {
        if (dynamic_cast<const domain::ContinuousPointsScale*>(&scale)) {
            return {"continuous", scale.maximum().getValue(), {}, {}};
        }
        if (const auto* rounded = dynamic_cast<const domain::RoundedPointsScale*>(&scale)) {
            return {"rounded", rounded->maximum().getValue(), {}, roundingName(rounded->rounding())};
        }
        if (const auto* integer = dynamic_cast<const domain::IntegerMarkScale*>(&scale)) {
            return {"integer", integer->maximum().getValue(), integer->minimum().getValue(), roundingName(integer->rounding())};
        }
        throw std::invalid_argument("Unsupported grading scale configuration");
    }
}
