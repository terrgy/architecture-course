#pragma once
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include "total/fraction_strategy.hpp"
#include "total/grading_scale.hpp"
#include "total/strategy_value.hpp"

namespace pos::infrastructure::repo {
    // Storage representations. These identifiers and optional columns are not domain state.
    struct FractionRecord {
        std::string method;
        std::map<std::uint64_t, double> weights;
    };
    struct ScaleRecord {
        std::string method;
        double maximum;
        std::optional<double> minimum;
        std::optional<std::string> rounding;
    };

    class FractionStrategyCodec {
    public:
        FractionRecord encode(const domain::FractionStrategy& strategy) const;
        domain::StrategyValue<domain::FractionStrategy> decode(const FractionRecord& record) const;
    };
    class GradingScaleCodec {
    public:
        ScaleRecord encode(const domain::GradingScale& scale) const;
        domain::StrategyValue<domain::GradingScale> decode(const ScaleRecord& record) const;
    };
}
