#pragma once
#include <memory>
#include "fraction.hpp"
#include "total.hpp"

namespace pos::domain {
    // All supported scales produce bounded, nonnegative numeric totals.
    class TotalScale {
    public:
        virtual ~TotalScale() = default;
        [[nodiscard]] virtual Total apply(Fraction fraction) const = 0;
        [[nodiscard]] virtual MaxTotalScore maximum() const = 0;
        [[nodiscard]] virtual std::unique_ptr<TotalScale> clone() const = 0;
    };
}
