#include "support/rubric_fixtures.hpp"

namespace fixtures = pos::test_support;

#include <gtest/gtest.h>

#include <stdexcept>

#include "total/total_calculator.hpp"

namespace pos::domain::test {
    namespace {
        constexpr StudentAssessmentId kAssessmentId{StudentId{17}, RubricId{7}};
        constexpr CriterionId kHomeworkId{3};
        constexpr CriterionId kProjectId{4};

        void expectTotal(const Rubric& rubric, const StudentAssessment& assessment,
                         double expected_score, double expected_maximum) {
            const auto total = TotalCalculator::calculateTotalScore(rubric, assessment);

            ASSERT_TRUE(total.has_value());
            EXPECT_DOUBLE_EQ(total->getScore().getValue(), expected_score);
            EXPECT_DOUBLE_EQ(total->getMaxTotalScore().getValue(), expected_maximum);
        }

        class TotalCalculatorTest : public ::testing::Test {
        protected:
            void SetUp() override {
                fixtures::addWeightedCriterion(rubric, kHomeworkId, Name{"Homework"}, MaxCriterionScore{12}, CriterionWeight{2});
                fixtures::addWeightedCriterion(rubric, kProjectId, Name{"Project"}, MaxCriterionScore{8}, CriterionWeight{3});
            }

            Rubric rubric = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{40});
            StudentAssessment assessment{kAssessmentId};
        };

        TEST_F(TotalCalculatorTest, CombinesScoresWithDifferentMaximaAndWeights) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{3});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{6});

            // Homework earns 1/4 at weight 2. Project earns 3/4 at weight 3.
            expectTotal(rubric, assessment, 22, 40);
        }

        TEST_F(TotalCalculatorTest, IncludesWeightOfCriteriaWithoutEvaluations) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{3});

            expectTotal(rubric, assessment, 4, 40);
        }

        TEST_F(TotalCalculatorTest, ReturnsZeroForAnEnrollmentWithoutEvaluationsInANonemptyRubric) {
            expectTotal(rubric, assessment, 0, 40);
        }

        TEST_F(TotalCalculatorTest, ReturnsNoTotalForARubricWithoutCriteria) {
            const Rubric empty = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{40});

            EXPECT_FALSE(TotalCalculator::calculateTotalScore(empty, assessment).has_value());
        }

        TEST_F(TotalCalculatorTest, RejectsAssessmentForAnotherRubric) {
            const StudentAssessment unrelated{StudentAssessmentId{kAssessmentId.student_id, RubricId{8}}};

            EXPECT_THROW((void)TotalCalculator::calculateTotalScore(rubric, unrelated), std::invalid_argument);
        }

        TEST_F(TotalCalculatorTest, RejectsAssessmentForAnotherRubricEvenWhenRubricIsEmpty) {
            const Rubric unrelated = fixtures::weightedRubric(RubricId{8}, Name{"Another Course"}, MaxTotalScore{40});

            EXPECT_THROW((void)TotalCalculator::calculateTotalScore(unrelated, assessment), std::invalid_argument);
        }

        TEST_F(TotalCalculatorTest, RecalculatesAfterEvaluationCorrectionAndCancellation) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{3});
            expectTotal(rubric, assessment, 4, 40);

            assessment.correctEvaluation(rubric, kHomeworkId, EvaluationScore{9});
            expectTotal(rubric, assessment, 12, 40);

            assessment.cancelEvaluation(rubric, kHomeworkId);
            expectTotal(rubric, assessment, 0, 40);
        }

        TEST_F(TotalCalculatorTest, UsesCurrentRubricMaximum) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{3});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{6});

            rubric.changeTotalScale(fixtures::continuous(MaxTotalScore{80}));

            expectTotal(rubric, assessment, 44, 80);
        }

        TEST_F(TotalCalculatorTest, UsesCurrentCriterionMaximumAndWeight) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{3});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{6});
            const Rubric updated{RubricState{
                .id = kAssessmentId.rubric_id,
                .name = Name{"Course"},
                .criteria = {
                    Criterion{kHomeworkId, Name{"Homework"}, MaxCriterionScore{6}},
                    Criterion{kProjectId, Name{"Project"}, MaxCriterionScore{8}},
                },
                .fractionStrategy = fixtures::weighted({{kHomeworkId, CriterionWeight{1}}, {kProjectId, CriterionWeight{3}}}),
                .totalScale = fixtures::continuous(MaxTotalScore{40}),
            }};

            // Homework now earns 1/2 at weight 1. Project still earns 3/4 at weight 3.
            expectTotal(updated, assessment, 27.5, 40);
        }

        TEST_F(TotalCalculatorTest, HandlesLargeFiniteWeightsAndScoresWithoutOverflow) {
            constexpr double maximum = 1e308;
            Rubric large = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{maximum});
            fixtures::addWeightedCriterion(large, kHomeworkId, Name{"Homework"}, MaxCriterionScore{maximum}, CriterionWeight{maximum});
            fixtures::addWeightedCriterion(large, kProjectId, Name{"Project"}, MaxCriterionScore{maximum}, CriterionWeight{maximum});
            assessment.recordEvaluation(large, kHomeworkId, EvaluationScore{5e307});
            assessment.recordEvaluation(large, kProjectId, EvaluationScore{maximum});

            expectTotal(large, assessment, 7.5e307, maximum);
        }

        class FullCreditTest : public ::testing::TestWithParam<double> {};

        TEST_P(FullCreditTest, EarnsExactlyTheRubricMaximumWithUnequalWeights) {
            const double maximum = GetParam();
            Rubric rubric = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{maximum});
            fixtures::addWeightedCriterion(rubric, kHomeworkId, Name{"Homework"}, MaxCriterionScore{12}, CriterionWeight{1});
            fixtures::addWeightedCriterion(rubric, kProjectId, Name{"Project"}, MaxCriterionScore{8}, CriterionWeight{12});
            StudentAssessment assessment{kAssessmentId};
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{12});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{8});

            const auto total = TotalCalculator::calculateTotalScore(rubric, assessment);
            ASSERT_TRUE(total.has_value());
            EXPECT_EQ(total->getScore().getValue(), maximum);
            EXPECT_EQ(total->getMaxTotalScore().getValue(), maximum);
        }

        INSTANTIATE_TEST_SUITE_P(
            RubricMaxima, FullCreditTest, ::testing::Values(30.0, 1e308),
            [](const ::testing::TestParamInfo<double>& info) {
                return info.param == 30.0 ? "ThirtyPoints" : "LargeMaximum";
            });
    }
}
