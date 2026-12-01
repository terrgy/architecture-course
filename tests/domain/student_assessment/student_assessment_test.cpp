#include "support/rubric_fixtures.hpp"

namespace fixtures = pos::test_support;

#include <gtest/gtest.h>

#include <cmath>
#include <stdexcept>

#include "student_assessment/student_assessment.hpp"

namespace pos::domain::test {
    namespace {
        constexpr StudentAssessmentId kAssessmentId{StudentId{17}, RubricId{7}};
        constexpr CriterionId kHomeworkId{3};
        constexpr CriterionId kProjectId{4};
        constexpr CriterionId kUnknownCriterionId{99};

        class StudentAssessmentTest : public ::testing::Test {
        protected:
            void SetUp() override {
                fixtures::addWeightedCriterion(rubric, kHomeworkId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{1});
                fixtures::addWeightedCriterion(rubric, kProjectId, Name{"Project"}, MaxCriterionScore{20}, CriterionWeight{2});
            }

            Rubric rubric = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{30});
            StudentAssessment assessment{kAssessmentId};
        };

        TEST_F(StudentAssessmentTest, NewEnrollmentHasNoEvaluations) {
            EXPECT_EQ(assessment.getId(), kAssessmentId);
            EXPECT_FALSE(assessment.hasEvaluation(rubric, kHomeworkId));
            EXPECT_FALSE(assessment.getEvaluation(rubric, kHomeworkId).has_value());
            EXPECT_TRUE(assessment.getState().evaluations.empty());
        }

        TEST_F(StudentAssessmentTest, RecordsZeroAndMaximumAsEvaluations) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{0});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{20});

            EXPECT_TRUE(assessment.hasEvaluation(rubric, kHomeworkId));
            const auto homework = assessment.getEvaluation(rubric, kHomeworkId);
            const auto project = assessment.getEvaluation(rubric, kProjectId);
            ASSERT_TRUE(homework.has_value());
            ASSERT_TRUE(project.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 0);
            EXPECT_DOUBLE_EQ(project->getValue(), 20);
        }

        TEST_F(StudentAssessmentTest, CorrectsExistingEvaluationToEitherBoundary) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{5});

            assessment.correctEvaluation(rubric, kHomeworkId, EvaluationScore{0});
            const auto zero = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(zero.has_value());
            EXPECT_DOUBLE_EQ(zero->getValue(), 0);

            assessment.correctEvaluation(rubric, kHomeworkId, EvaluationScore{10});
            const auto full_credit = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(full_credit.has_value());
            EXPECT_DOUBLE_EQ(full_credit->getValue(), 10);
            EXPECT_EQ(assessment.getState().evaluations.size(), 1);
        }

        TEST_F(StudentAssessmentTest, CancellationRemovesOnlyTheSelectedEvaluationAndPreservesEnrollment) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{0});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{15});

            assessment.cancelEvaluation(rubric, kHomeworkId);

            EXPECT_FALSE(assessment.hasEvaluation(rubric, kHomeworkId));
            const auto project = assessment.getEvaluation(rubric, kProjectId);
            ASSERT_TRUE(project.has_value());
            EXPECT_DOUBLE_EQ(project->getValue(), 15);

            assessment.cancelEvaluation(rubric, kProjectId);

            EXPECT_EQ(assessment.getId(), kAssessmentId);
            EXPECT_TRUE(assessment.getState().evaluations.empty());
        }

        TEST_F(StudentAssessmentTest, RejectsRecordingAboveCriterionMaximum) {
            const EvaluationScore score{std::nextafter(10.0, 11.0)};

            EXPECT_THROW(assessment.recordEvaluation(rubric, kHomeworkId, score), std::invalid_argument);
            EXPECT_TRUE(assessment.getState().evaluations.empty());
        }

        TEST_F(StudentAssessmentTest, RejectsCorrectionAboveCriterionMaximumAndPreservesOriginalScore) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{7});
            const EvaluationScore score{std::nextafter(10.0, 11.0)};

            EXPECT_THROW(assessment.correctEvaluation(rubric, kHomeworkId, score), std::invalid_argument);
            const auto homework = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(homework.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 7);
        }

        TEST_F(StudentAssessmentTest, RejectsDuplicateEvaluationEvenWhenTheExistingScoreIsZero) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{0});

            EXPECT_THROW(
                assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{7}), std::invalid_argument);
            const auto homework = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(homework.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 0);
        }

        TEST_F(StudentAssessmentTest, RejectsCorrectionAndCancellationWhenThereIsNoEvaluation) {
            EXPECT_THROW(
                assessment.correctEvaluation(rubric, kHomeworkId, EvaluationScore{7}), std::invalid_argument);
            EXPECT_THROW(assessment.cancelEvaluation(rubric, kHomeworkId), std::invalid_argument);
            EXPECT_TRUE(assessment.getState().evaluations.empty());
        }

        TEST_F(StudentAssessmentTest, RejectsUnknownCriterionInEveryEvaluationOperation) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{7});

            EXPECT_THROW(assessment.recordEvaluation(rubric, kUnknownCriterionId, EvaluationScore{0}),
                         std::invalid_argument);
            EXPECT_THROW(assessment.correctEvaluation(rubric, kUnknownCriterionId, EvaluationScore{0}),
                         std::invalid_argument);
            EXPECT_THROW(assessment.cancelEvaluation(rubric, kUnknownCriterionId), std::invalid_argument);
            EXPECT_THROW((void)assessment.hasEvaluation(rubric, kUnknownCriterionId), std::invalid_argument);
            EXPECT_THROW((void)assessment.getEvaluation(rubric, kUnknownCriterionId), std::invalid_argument);

            EXPECT_EQ(assessment.getState().evaluations.size(), 1);
            const auto homework = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(homework.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 7);
        }

        TEST_F(StudentAssessmentTest, RejectsAnotherRubricEvenWhenCriterionIdsOverlap) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{7});
            auto unrelated_state = rubric.getState();
            unrelated_state.id = RubricId{8};
            const Rubric unrelated{unrelated_state};

            EXPECT_THROW(assessment.recordEvaluation(unrelated, kProjectId, EvaluationScore{0}),
                         std::invalid_argument);
            EXPECT_THROW(assessment.correctEvaluation(unrelated, kHomeworkId, EvaluationScore{0}),
                         std::invalid_argument);
            EXPECT_THROW(assessment.cancelEvaluation(unrelated, kHomeworkId), std::invalid_argument);
            EXPECT_THROW((void)assessment.hasEvaluation(unrelated, kHomeworkId), std::invalid_argument);
            EXPECT_THROW((void)assessment.getEvaluation(unrelated, kHomeworkId), std::invalid_argument);

            EXPECT_EQ(assessment.getState().evaluations.size(), 1);
            const auto homework = assessment.getEvaluation(rubric, kHomeworkId);
            ASSERT_TRUE(homework.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 7);
        }

        TEST_F(StudentAssessmentTest, SnapshotIsDetachedAndRestorationPreservesZeroAndFullCredit) {
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{0});
            assessment.recordEvaluation(rubric, kProjectId, EvaluationScore{20});
            auto snapshot = assessment.getState();

            assessment.correctEvaluation(rubric, kHomeworkId, EvaluationScore{7});
            assessment.cancelEvaluation(rubric, kProjectId);
            const StudentAssessment restored{rubric, snapshot};
            snapshot.evaluations.clear();

            EXPECT_EQ(restored.getId(), kAssessmentId);
            const auto homework = restored.getEvaluation(rubric, kHomeworkId);
            const auto project = restored.getEvaluation(rubric, kProjectId);
            ASSERT_TRUE(homework.has_value());
            ASSERT_TRUE(project.has_value());
            EXPECT_DOUBLE_EQ(homework->getValue(), 0);
            EXPECT_DOUBLE_EQ(project->getValue(), 20);
        }

        TEST_F(StudentAssessmentTest, RestoresEmptyEnrollment) {
            const StudentAssessment restored{rubric, assessment.getState()};

            EXPECT_EQ(restored.getId(), kAssessmentId);
            EXPECT_FALSE(restored.hasEvaluation(rubric, kHomeworkId));
        }

        TEST_F(StudentAssessmentTest, ReconstructionRejectsUnknownCriteria) {
            const AssessmentState snapshot{kAssessmentId, {{kUnknownCriterionId, EvaluationScore{0}}}};

            EXPECT_THROW((StudentAssessment{rubric, snapshot}), std::invalid_argument);
        }

        TEST_F(StudentAssessmentTest, ReconstructionRejectsEvaluationsAboveCurrentMaximum) {
            const AssessmentState snapshot{kAssessmentId, {{kHomeworkId, EvaluationScore{11}}}};

            EXPECT_THROW((StudentAssessment{rubric, snapshot}), std::invalid_argument);
        }

        TEST_F(StudentAssessmentTest, ReconstructionRejectsMismatchedRubricEvenForEmptyEnrollment) {
            const AssessmentState snapshot{StudentAssessmentId{kAssessmentId.student_id, RubricId{8}}, {}};

            EXPECT_THROW((StudentAssessment{rubric, snapshot}), std::invalid_argument);
        }
    }
}
