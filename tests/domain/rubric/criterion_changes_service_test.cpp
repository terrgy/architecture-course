#include <gmock/gmock.h>

#include <optional>
#include <stdexcept>

#include "rubric/criterion_changes_service.hpp"
#include "support/mock_student_assessment_repository.hpp"

namespace pos::domain::test {
    namespace {
        using ::testing::NiceMock;
        using ::testing::Return;

        constexpr RubricId kRubricId{7};
        constexpr CriterionId kHomeworkId{3};
        constexpr CriterionId kProjectId{4};
        constexpr CriterionId kUnknownCriterionId{99};

        class CriterionChangesServiceTest : public ::testing::Test {
        protected:
            void SetUp() override {
                rubric.addCriterion(kHomeworkId, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});
                rubric.addCriterion(kProjectId, Name{"Project"}, MaxCriterionScore{20}, CriterionWeight{3});
            }

            NiceMock<MockStudentAssessmentRepository> assessments;
            CriterionChangesService service{assessments};
            Rubric rubric{kRubricId, Name{"Course"}, MaxTotalScore{30}};
        };

        TEST_F(CriterionChangesServiceTest, AllowsMaximumEqualToHighestGradeAndUpdatesWeight) {
            EXPECT_CALL(assessments, highestScoreFor(kRubricId, kHomeworkId))
                .WillOnce(Return(EvaluationScore{8}));

            service.changeSettings(rubric, kHomeworkId, MaxCriterionScore{8}, CriterionWeight{4});

            const auto* homework = rubric.findCriterion(kHomeworkId);
            ASSERT_NE(homework, nullptr);
            EXPECT_DOUBLE_EQ(homework->getMaxScore().getValue(), 8);
            EXPECT_DOUBLE_EQ(homework->getWeight().getValue(), 4);
        }

        TEST_F(CriterionChangesServiceTest, RejectsMaximumBelowHighestGradeAndPreservesBothSettings) {
            EXPECT_CALL(assessments, highestScoreFor(kRubricId, kHomeworkId))
                .WillOnce(Return(EvaluationScore{8}));

            EXPECT_THROW(
                service.changeSettings(rubric, kHomeworkId, MaxCriterionScore{7}, CriterionWeight{4}),
                std::domain_error);

            const auto* homework = rubric.findCriterion(kHomeworkId);
            ASSERT_NE(homework, nullptr);
            EXPECT_DOUBLE_EQ(homework->getMaxScore().getValue(), 10);
            EXPECT_DOUBLE_EQ(homework->getWeight().getValue(), 2);
        }

        TEST_F(CriterionChangesServiceTest, AllowsLoweringMaximumForAnUngradedCriterion) {
            EXPECT_CALL(assessments, highestScoreFor(kRubricId, kHomeworkId))
                .WillOnce(Return(std::nullopt));

            service.changeSettings(rubric, kHomeworkId, MaxCriterionScore{1}, CriterionWeight{4});

            const auto* homework = rubric.findCriterion(kHomeworkId);
            ASSERT_NE(homework, nullptr);
            EXPECT_DOUBLE_EQ(homework->getMaxScore().getValue(), 1);
            EXPECT_DOUBLE_EQ(homework->getWeight().getValue(), 4);
        }

        TEST_F(CriterionChangesServiceTest, RejectsChangesToUnknownCriterion) {
            EXPECT_THROW(
                service.changeSettings(rubric, kUnknownCriterionId, MaxCriterionScore{7}, CriterionWeight{4}),
                std::invalid_argument);

            EXPECT_EQ(rubric.getCriteria().size(), 2);
        }

        TEST_F(CriterionChangesServiceTest, RemovesOnlyTheSelectedUngradedCriterion) {
            EXPECT_CALL(assessments, hasEvaluationsFor(kRubricId, kHomeworkId)).WillOnce(Return(false));

            service.remove(rubric, kHomeworkId);

            EXPECT_EQ(rubric.findCriterion(kHomeworkId), nullptr);
            EXPECT_NE(rubric.findCriterion(kProjectId), nullptr);
            EXPECT_EQ(rubric.getCriteria().size(), 1);
        }

        TEST_F(CriterionChangesServiceTest, RecordedZeroBlocksCriterionRemoval) {
            StudentAssessment assessment{StudentAssessmentId{StudentId{17}, kRubricId}};
            assessment.recordEvaluation(rubric, kHomeworkId, EvaluationScore{0});
            EXPECT_CALL(assessments, hasEvaluationsFor(kRubricId, kHomeworkId))
                .WillOnce(Return(assessment.hasEvaluation(rubric, kHomeworkId)));

            EXPECT_THROW(service.remove(rubric, kHomeworkId), std::domain_error);

            EXPECT_NE(rubric.findCriterion(kHomeworkId), nullptr);
        }

        TEST_F(CriterionChangesServiceTest, RejectsRemovingUnknownCriterion) {
            EXPECT_THROW(service.remove(rubric, kUnknownCriterionId), std::invalid_argument);

            EXPECT_EQ(rubric.getCriteria().size(), 2);
        }
    }
}
