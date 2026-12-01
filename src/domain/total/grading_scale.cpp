#include "continuous_points_scale.hpp"
#include "rounded_points_scale.hpp"
#include "integer_mark_scale.hpp"
#include <algorithm>

namespace pos::domain {
    namespace {
        void validateRounding(RoundingMode mode) {
            switch (mode) {
                case RoundingMode::Floor: case RoundingMode::Ceil: case RoundingMode::Nearest: return;
            }
            throw std::invalid_argument("Unknown rounding mode");
        }
        void requireInteger(double value) {
            if (std::trunc(value) != value) throw std::invalid_argument("Integer scales require integer bounds");
        }
        double roundScore(double value, RoundingMode mode) {
            switch (mode) {
                case RoundingMode::Floor: return std::floor(value);
                case RoundingMode::Ceil: return std::ceil(value);
                case RoundingMode::Nearest: return std::round(value); // Half up for nonnegative scores.
            }
            throw std::invalid_argument("Unknown rounding mode");
        }
    }

    Total ContinuousPointsScale::apply(Fraction fraction) const {
        return Total{TotalScore{m_maximum.getValue() * fraction.getValue()}, m_maximum};
    }
    std::unique_ptr<GradingScale> ContinuousPointsScale::clone() const { return std::make_unique<ContinuousPointsScale>(*this); }

    RoundedPointsScale::RoundedPointsScale(MaxTotalScore maximum, RoundingMode rounding)
        : m_maximum(maximum), m_rounding(rounding) {
        requireInteger(maximum.getValue());
        validateRounding(rounding);
    }
    Total RoundedPointsScale::apply(Fraction fraction) const {
        return Total{TotalScore{roundScore(m_maximum.getValue() * fraction.getValue(), m_rounding)}, m_maximum};
    }
    std::unique_ptr<GradingScale> RoundedPointsScale::clone() const { return std::make_unique<RoundedPointsScale>(*this); }

    IntegerMarkScale::IntegerMarkScale(MaxTotalScore maximum, TotalScore minimum, RoundingMode rounding)
        : m_maximum(maximum), m_minimum(minimum), m_rounding(rounding) {
        requireInteger(maximum.getValue());
        requireInteger(minimum.getValue());
        if (minimum.getValue() > maximum.getValue()) throw std::invalid_argument("Minimum mark exceeds maximum");
        validateRounding(rounding);
    }
    Total IntegerMarkScale::apply(Fraction fraction) const {
        return Total{TotalScore{std::max(m_minimum.getValue(),
            roundScore(m_maximum.getValue() * fraction.getValue(), m_rounding))}, m_maximum};
    }
    std::unique_ptr<GradingScale> IntegerMarkScale::clone() const { return std::make_unique<IntegerMarkScale>(*this); }

}
