#pragma once
#include <memory>
#include "fraction.hpp"
#include "total.hpp"

namespace pos::domain {
    // All supported scales produce bounded, nonnegative numeric totals.
    class GradingScale {
    public:
        virtual ~GradingScale() = default;
        [[nodiscard]] virtual Total apply(Fraction fraction) const = 0;
        [[nodiscard]] virtual MaxTotalScore maximum() const = 0;
        [[nodiscard]] virtual std::unique_ptr<GradingScale> clone() const = 0;
    };
}
