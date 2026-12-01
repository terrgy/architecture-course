#include "calculation_codec.hpp"
#include "total/weighted_average_strategy.hpp"
#include "total/equal_average_strategy.hpp"
#include "total/continuous_points_scale.hpp"
#include "total/rounded_points_scale.hpp"
#include "total/integer_mark_scale.hpp"

namespace pos::infrastructure::repo {
    namespace {
        std::string encodeRounding(domain::RoundingMode mode) {
            switch (mode) {
                case domain::RoundingMode::Floor: return "floor";
                case domain::RoundingMode::Ceil: return "ceil";
                case domain::RoundingMode::Nearest: return "nearest";
            }
            throw std::invalid_argument("Unsupported rounding mode in storage");
        }
        domain::RoundingMode decodeRounding(const std::optional<std::string>& value) {
            if (value == "floor") return domain::RoundingMode::Floor;
            if (value == "ceil") return domain::RoundingMode::Ceil;
            if (value == "nearest") return domain::RoundingMode::Nearest;
            throw std::invalid_argument("Missing or unsupported persisted rounding mode");
        }
    }

    FractionRecord FractionStrategyCodec::encode(const domain::FractionStrategy& strategy) const {
        if (const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&strategy)) {
            FractionRecord record{"weighted", {}};
            for (const auto& [id, weight] : weighted->weights()) record.weights.emplace(id.value, weight.getValue());
            return record;
        }
        if (dynamic_cast<const domain::EqualAverageStrategy*>(&strategy)) return {"equal", {}};
        throw std::invalid_argument("Unsupported fraction strategy in storage");
    }
    domain::StrategyValue<domain::FractionStrategy> FractionStrategyCodec::decode(const FractionRecord& record) const {
        if (record.method == "equal") {
            if (!record.weights.empty()) throw std::invalid_argument("Equal average has no criterion weights");
            return domain::StrategyValue<domain::FractionStrategy>{std::make_unique<domain::EqualAverageStrategy>()};
        }
        if (record.method == "weighted") {
            domain::WeightedAverageStrategy::Weights weights;
            for (const auto& [id, weight] : record.weights) weights.emplace(domain::CriterionId{id}, domain::CriterionWeight{weight});
            return domain::StrategyValue<domain::FractionStrategy>{std::make_unique<domain::WeightedAverageStrategy>(std::move(weights))};
        }
        throw std::invalid_argument("Unsupported persisted fraction strategy");
    }

    ScaleRecord GradingScaleCodec::encode(const domain::GradingScale& scale) const {
        if (dynamic_cast<const domain::ContinuousPointsScale*>(&scale)) return {"continuous", scale.maximum().getValue(), {}, {}};
        if (const auto* rounded = dynamic_cast<const domain::RoundedPointsScale*>(&scale)) {
            return {"rounded", rounded->maximum().getValue(), {}, encodeRounding(rounded->rounding())};
        }
        if (const auto* integer = dynamic_cast<const domain::IntegerMarkScale*>(&scale)) {
            return {"integer", integer->maximum().getValue(), integer->minimum().getValue(), encodeRounding(integer->rounding())};
        }
        throw std::invalid_argument("Unsupported grading scale in storage");
    }
    domain::StrategyValue<domain::GradingScale> GradingScaleCodec::decode(const ScaleRecord& record) const {
        const domain::MaxTotalScore maximum{record.maximum};
        if (record.method == "continuous") {
            if (record.minimum || record.rounding) throw std::invalid_argument("Invalid persisted continuous scale");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::ContinuousPointsScale>(maximum)};
        }
        if (record.method == "rounded") {
            if (record.minimum) throw std::invalid_argument("Invalid persisted rounded scale");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::RoundedPointsScale>(maximum, decodeRounding(record.rounding))};
        }
        if (record.method == "integer") {
            if (!record.minimum) throw std::invalid_argument("Missing persisted minimum mark");
            return domain::StrategyValue<domain::GradingScale>{std::make_unique<domain::IntegerMarkScale>(
                maximum, domain::TotalScore{*record.minimum}, decodeRounding(record.rounding))};
        }
        throw std::invalid_argument("Unsupported persisted grading scale");
    }
}
