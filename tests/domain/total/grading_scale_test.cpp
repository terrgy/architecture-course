#include <gtest/gtest.h>
#include <limits>
#include "total/continuous_points_scale.hpp"
#include "total/rounded_points_scale.hpp"
#include "total/integer_mark_scale.hpp"

namespace pos::domain::test {
    TEST(FractionTest, RejectsValuesOutsideItsContract) {
        for (const double value : {-0.01, 1.01, std::numeric_limits<double>::infinity(),
                                   std::numeric_limits<double>::quiet_NaN()}) {
            EXPECT_THROW((void)Fraction{value}, std::invalid_argument);
        }
        EXPECT_EQ(Fraction{0}.getValue(), 0);
        EXPECT_EQ(Fraction{1}.getValue(), 1);
    }

    TEST(GradingScaleTest, RoundingChangesTheOfficialScoreWithHalfUpTies) {
        const RoundedPointsScale floor{MaxTotalScore{10}, RoundingMode::Floor};
        const RoundedPointsScale ceil{MaxTotalScore{10}, RoundingMode::Ceil};
        const RoundedPointsScale nearest{MaxTotalScore{10}, RoundingMode::Nearest};
        EXPECT_EQ(floor.apply(Fraction{0.65}).getScore().getValue(), 6);
        EXPECT_EQ(ceil.apply(Fraction{0.65}).getScore().getValue(), 7);
        EXPECT_EQ(nearest.apply(Fraction{0.65}).getScore().getValue(), 7);
        EXPECT_EQ(nearest.apply(Fraction{0.64}).getScore().getValue(), 6);
        EXPECT_EQ(ceil.apply(Fraction{0}).getScore().getValue(), 0);
        EXPECT_EQ(ceil.apply(Fraction{1}).getScore().getValue(), 10);
    }

    TEST(GradingScaleTest, IntegerMarksRoundEarnedPointsBeforeEnforcingTheMinimum) {
        const IntegerMarkScale scale{MaxTotalScore{10}, TotalScore{2}, RoundingMode::Nearest};
        for (const auto [fraction, expected] : {std::pair{0.0, 2.0}, {0.1, 2.0}, {0.5, 5.0}, {0.65, 7.0}, {1.0, 10.0}}) {
            EXPECT_EQ(scale.apply(Fraction{fraction}).getScore().getValue(), expected);
        }
        EXPECT_EQ(scale.apply(Fraction{0}).getMaxTotalScore().getValue(), 10);
    }

    TEST(GradingScaleTest, InvalidIntegerBoundsAndModesAreRejected) {
        EXPECT_THROW((RoundedPointsScale{MaxTotalScore{9.5}, RoundingMode::Ceil}), std::invalid_argument);
        EXPECT_THROW((IntegerMarkScale{MaxTotalScore{10}, TotalScore{2.5}, RoundingMode::Nearest}), std::invalid_argument);
        EXPECT_THROW((IntegerMarkScale{MaxTotalScore{10}, TotalScore{11}, RoundingMode::Nearest}), std::invalid_argument);
        EXPECT_THROW((RoundedPointsScale{MaxTotalScore{10}, static_cast<RoundingMode>(99)}), std::invalid_argument);
        const IntegerMarkScale scale{MaxTotalScore{10}, TotalScore{2}, RoundingMode::Nearest};
        EXPECT_THROW((IntegerMarkScale{MaxTotalScore{1}, scale.minimum(), scale.rounding()}), std::invalid_argument);
        EXPECT_EQ(scale.maximum().getValue(), 10);
    }

    TEST(GradingScaleTest, ContinuousScaleSupportsFractionalAndHugeMaxima) {
        EXPECT_EQ(ContinuousPointsScale{MaxTotalScore{9.5}}.apply(Fraction{1}).getScore().getValue(), 9.5);
        EXPECT_EQ(ContinuousPointsScale{MaxTotalScore{1e308}}.apply(Fraction{0.75}).getScore().getValue(), 7.5e307);
    }

}
