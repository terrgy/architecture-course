#pragma once
#include "total_scale.hpp"
#include "rounding_mode.hpp"

namespace pos::domain {
    class IntegerMarkScale final : public TotalScale {
    public:
        IntegerMarkScale(MaxTotalScore maximum, TotalScore minimum, RoundingMode rounding);
        Total apply(Fraction fraction) const override;
        MaxTotalScore maximum() const override { return m_maximum; }
        std::unique_ptr<TotalScale> clone() const override;
        TotalScore minimum() const { return m_minimum; }
        RoundingMode rounding() const { return m_rounding; }
    private:
        MaxTotalScore m_maximum;
        TotalScore m_minimum;
        RoundingMode m_rounding;
    };
}
