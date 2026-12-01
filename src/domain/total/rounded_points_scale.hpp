#pragma once
#include "grading_scale.hpp"
#include "rounding_mode.hpp"

namespace pos::domain {
    class RoundedPointsScale final : public GradingScale {
    public:
        RoundedPointsScale(MaxTotalScore maximum, RoundingMode rounding);
        Total apply(Fraction fraction) const override;
        MaxTotalScore maximum() const override { return m_maximum; }
        std::unique_ptr<GradingScale> clone() const override;
        RoundingMode rounding() const { return m_rounding; }
    private:
        MaxTotalScore m_maximum;
        RoundingMode m_rounding;
    };
}
