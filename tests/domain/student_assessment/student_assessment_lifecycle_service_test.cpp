#include "support/rubric_fixtures.hpp"

namespace fixtures = pos::test_support;

#include <gmock/gmock.h>

#include <stdexcept>

#include "student_assessment/student_assessment_lifecycle_service.hpp"
#include "support/mock_rubric_repository.hpp"
#include "support/mock_student_assessment_repository.hpp"
#include "support/mock_student_repository.hpp"

namespace pos::domain::test {
    namespace {
        using ::testing::_;
        using ::testing::AllOf;
        using ::testing::Field;
        using ::testing::IsEmpty;
        using ::testing::NiceMock;
        using ::testing::Property;
        using ::testing::Return;

        constexpr StudentAssessmentId kAssessmentId{StudentId{17}, RubricId{7}};

        class StudentAssessmentLifecycleServiceTest : public ::testing::Test {
        protected:
            void expectBothParentsExist() {
                EXPECT_CALL(students, exists(kAssessmentId.student_id)).WillOnce(Return(true));
                EXPECT_CALL(rubrics, exists(kAssessmentId.rubric_id)).WillOnce(Return(true));
            }

            NiceMock<MockStudentRepository> students;
            NiceMock<MockRubricRepository> rubrics;
            NiceMock<MockStudentAssessmentRepository> assessments;
            StudentAssessmentLifecycleService service{assessments, students, rubrics};
        };

        TEST_F(StudentAssessmentLifecycleServiceTest, EnrollsStudentWithAnEmptyAssessmentForThePair) {
            expectBothParentsExist();
            EXPECT_CALL(assessments, exists(kAssessmentId)).WillOnce(Return(false));
            EXPECT_CALL(assessments, add(AllOf(
                Property(&StudentAssessment::getId, kAssessmentId),
                Property(&StudentAssessment::getState, Field(&AssessmentState::evaluations, IsEmpty())))));

            EXPECT_EQ(service.enrollStudentInRubric(kAssessmentId.student_id, kAssessmentId.rubric_id),
                      kAssessmentId);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsEnrollmentWhenStudentDoesNotExist) {
            EXPECT_CALL(students, exists(kAssessmentId.student_id)).WillOnce(Return(false));
            EXPECT_CALL(assessments, add(_)).Times(0);

            EXPECT_THROW(service.enrollStudentInRubric(kAssessmentId.student_id, kAssessmentId.rubric_id),
                         std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsEnrollmentWhenRubricDoesNotExist) {
            EXPECT_CALL(students, exists(kAssessmentId.student_id)).WillOnce(Return(true));
            EXPECT_CALL(rubrics, exists(kAssessmentId.rubric_id)).WillOnce(Return(false));
            EXPECT_CALL(assessments, add(_)).Times(0);

            EXPECT_THROW(service.enrollStudentInRubric(kAssessmentId.student_id, kAssessmentId.rubric_id),
                         std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsDuplicateEnrollmentForTheSamePair) {
            expectBothParentsExist();
            EXPECT_CALL(assessments, exists(kAssessmentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, add(_)).Times(0);

            EXPECT_THROW(service.enrollStudentInRubric(kAssessmentId.student_id, kAssessmentId.rubric_id),
                         std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, UnenrollsStudentFromTheSpecifiedRubricWithoutEvaluations) {
            expectBothParentsExist();
            EXPECT_CALL(assessments, exists(kAssessmentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kAssessmentId)).WillOnce(Return(false));
            EXPECT_CALL(assessments, remove(kAssessmentId));

            service.unenrollStudentFromRubric(kAssessmentId);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsUnenrollmentWhenStudentDoesNotExist) {
            EXPECT_CALL(students, exists(kAssessmentId.student_id)).WillOnce(Return(false));
            EXPECT_CALL(assessments, remove(_)).Times(0);

            EXPECT_THROW(service.unenrollStudentFromRubric(kAssessmentId), std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsUnenrollmentWhenRubricDoesNotExist) {
            EXPECT_CALL(students, exists(kAssessmentId.student_id)).WillOnce(Return(true));
            EXPECT_CALL(rubrics, exists(kAssessmentId.rubric_id)).WillOnce(Return(false));
            EXPECT_CALL(assessments, remove(_)).Times(0);

            EXPECT_THROW(service.unenrollStudentFromRubric(kAssessmentId), std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RejectsUnenrollmentWhenThePairHasNoAssessment) {
            expectBothParentsExist();
            EXPECT_CALL(assessments, exists(kAssessmentId)).WillOnce(Return(false));
            EXPECT_CALL(assessments, remove(_)).Times(0);

            EXPECT_THROW(service.unenrollStudentFromRubric(kAssessmentId), std::domain_error);
        }

        TEST_F(StudentAssessmentLifecycleServiceTest, RecordedZeroBlocksUnenrollment) {
            const CriterionId homework_id{3};
            Rubric rubric = fixtures::weightedRubric(kAssessmentId.rubric_id, Name{"Course"}, MaxTotalScore{30});
            fixtures::addWeightedCriterion(rubric, homework_id, Name{"Homework"}, MaxCriterionScore{10}, CriterionWeight{2});
            StudentAssessment assessment{kAssessmentId};
            assessment.recordEvaluation(rubric, homework_id, EvaluationScore{0});

            expectBothParentsExist();
            EXPECT_CALL(assessments, exists(kAssessmentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kAssessmentId))
                .WillOnce(Return(assessment.hasEvaluation(rubric, homework_id)));
            EXPECT_CALL(assessments, remove(_)).Times(0);

            EXPECT_THROW(service.unenrollStudentFromRubric(kAssessmentId), std::domain_error);
        }
    }
}
