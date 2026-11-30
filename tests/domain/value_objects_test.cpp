#include <gtest/gtest.h>

#include <cmath>
#include <limits>
#include <stdexcept>
#include <utility>

#include "name.hpp"
#include "rubric/criterion_weight.hpp"
#include "scores.hpp"
#include "total/total.hpp"

namespace pos::domain::test {
    namespace {
        TEST(NameTest, RejectsEmptyName) {
            EXPECT_THROW(Name{""}, std::invalid_argument);
        }

        TEST(NameTest, MoveExpressionsPreserveTheSourceName) {
            Name source{"Ada Lovelace"};
            Name constructed{std::move(source)};
            Name assigned{"Grace Hopper"};
            assigned = std::move(source);

            EXPECT_EQ(source.getValue(), "Ada Lovelace");
            EXPECT_EQ(constructed.getValue(), source.getValue());
            EXPECT_EQ(assigned.getValue(), source.getValue());
        }

        struct NumericInput {
            const char* name;
            double value;
            bool is_finite_and_positive;
            bool is_finite_and_nonnegative;
        };

        class NumericValueTest : public ::testing::TestWithParam<NumericInput> {};

        template<class Value>
        void expectValidation(double input, bool valid) {
            if (valid) {
                EXPECT_EQ(Value{input}.getValue(), input);
            } else {
                EXPECT_THROW(Value{input}, std::invalid_argument);
            }
        }

        TEST_P(NumericValueTest, CriterionMaximumRequiresFinitePositiveValue) {
            expectValidation<MaxCriterionScore>(GetParam().value, GetParam().is_finite_and_positive);
        }

        TEST_P(NumericValueTest, TotalMaximumRequiresFinitePositiveValue) {
            expectValidation<MaxTotalScore>(GetParam().value, GetParam().is_finite_and_positive);
        }

        TEST_P(NumericValueTest, CriterionWeightRequiresFinitePositiveValue) {
            expectValidation<CriterionWeight>(GetParam().value, GetParam().is_finite_and_positive);
        }

        TEST_P(NumericValueTest, EvaluationScoreRequiresFiniteNonnegativeValue) {
            expectValidation<EvaluationScore>(GetParam().value, GetParam().is_finite_and_nonnegative);
        }

        TEST_P(NumericValueTest, TotalScoreRequiresFiniteNonnegativeValue) {
            expectValidation<TotalScore>(GetParam().value, GetParam().is_finite_and_nonnegative);
        }

        INSTANTIATE_TEST_SUITE_P(
            Boundaries,
            NumericValueTest,
            ::testing::Values(
                NumericInput{"Negative", -0.5, false, false},
                NumericInput{"Zero", 0.0, false, true},
                NumericInput{"NegativeZero", -0.0, false, true},
                NumericInput{"Fraction", 0.5, true, true},
                NumericInput{"SmallestPositive", std::numeric_limits<double>::denorm_min(), true, true},
                NumericInput{"LargestFinite", std::numeric_limits<double>::max(), true, true},
                NumericInput{"Infinity", std::numeric_limits<double>::infinity(), false, false},
                NumericInput{"NegativeInfinity", -std::numeric_limits<double>::infinity(), false, false},
                NumericInput{"NaN", std::numeric_limits<double>::quiet_NaN(), false, false}),
            [](const ::testing::TestParamInfo<NumericInput>& info) { return info.param.name; });

        TEST(TotalTest, AcceptsZeroAndFullCredit) {
            const Total zero{TotalScore{0}, MaxTotalScore{30}};
            const Total full_credit{TotalScore{30}, MaxTotalScore{30}};

            EXPECT_DOUBLE_EQ(zero.getScore().getValue(), 0);
            EXPECT_DOUBLE_EQ(full_credit.getScore().getValue(), 30);
            EXPECT_DOUBLE_EQ(full_credit.getMaxTotalScore().getValue(), 30);
        }

        TEST(TotalTest, RejectsScoreJustAboveMaximum) {
            const TotalScore score{std::nextafter(30.0, 31.0)};

            EXPECT_THROW((Total{score, MaxTotalScore{30}}), std::invalid_argument);
        }
    }
}
