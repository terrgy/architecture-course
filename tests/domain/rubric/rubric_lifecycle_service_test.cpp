#include <gmock/gmock.h>

#include <stdexcept>

#include "rubric/rubric_lifecycle_service.hpp"
#include "support/mock_rubric_repository.hpp"
#include "support/mock_student_assessment_repository.hpp"

namespace pos::domain::test {
    namespace {
        using ::testing::_;
        using ::testing::InSequence;
        using ::testing::NiceMock;
        using ::testing::Return;

        constexpr RubricId kRubricId{7};

        class RubricLifecycleServiceTest : public ::testing::Test {
        protected:
            NiceMock<MockRubricRepository> rubrics;
            NiceMock<MockStudentAssessmentRepository> assessments;
            RubricLifecycleService service{rubrics, assessments};
        };

        TEST_F(RubricLifecycleServiceTest, RejectsMissingRubricWithoutDeletingAnything) {
            EXPECT_CALL(rubrics, exists(kRubricId)).WillOnce(Return(false));
            EXPECT_CALL(assessments, removeEmptyForRubric(_)).Times(0);
            EXPECT_CALL(rubrics, remove(_)).Times(0);

            EXPECT_THROW(service.removeRubric(kRubricId), std::domain_error);
        }

        TEST_F(RubricLifecycleServiceTest, ARecordedEvaluationBlocksRubricAndEnrollmentRemoval) {
            EXPECT_CALL(rubrics, exists(kRubricId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kRubricId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, removeEmptyForRubric(_)).Times(0);
            EXPECT_CALL(rubrics, remove(_)).Times(0);

            EXPECT_THROW(service.removeRubric(kRubricId), std::domain_error);
        }

        TEST_F(RubricLifecycleServiceTest, RemovesEmptyEnrollmentsBeforeRubric) {
            EXPECT_CALL(rubrics, exists(kRubricId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kRubricId)).WillOnce(Return(false));
            {
                InSequence cleanup;
                EXPECT_CALL(assessments, removeEmptyForRubric(kRubricId));
                EXPECT_CALL(rubrics, remove(kRubricId));
            }

            service.removeRubric(kRubricId);
        }
    }
}
