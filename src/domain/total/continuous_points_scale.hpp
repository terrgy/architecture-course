#pragma once
#include "grading_scale.hpp"

namespace pos::domain {
    class ContinuousPointsScale final : public GradingScale {
    public:
        explicit ContinuousPointsScale(MaxTotalScore maximum) : m_maximum(maximum) {}
        Total apply(Fraction fraction) const override;
        MaxTotalScore maximum() const override { return m_maximum; }
        std::unique_ptr<GradingScale> clone() const override;
    private:
        MaxTotalScore m_maximum;
    };
}
