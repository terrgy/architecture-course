#include <gmock/gmock.h>

#include <stdexcept>

#include "student/student_lifecycle_service.hpp"
#include "support/mock_student_assessment_repository.hpp"
#include "support/mock_student_repository.hpp"

namespace pos::domain::test {
    namespace {
        using ::testing::_;
        using ::testing::InSequence;
        using ::testing::NiceMock;
        using ::testing::Return;

        constexpr StudentId kStudentId{17};

        class StudentLifecycleServiceTest : public ::testing::Test {
        protected:
            NiceMock<MockStudentRepository> students;
            NiceMock<MockStudentAssessmentRepository> assessments;
            StudentLifecycleService service{students, assessments};
        };

        TEST_F(StudentLifecycleServiceTest, RejectsMissingStudentWithoutDeletingAnything) {
            EXPECT_CALL(students, exists(kStudentId)).WillOnce(Return(false));
            EXPECT_CALL(assessments, removeEmptyForStudent(_)).Times(0);
            EXPECT_CALL(students, remove(_)).Times(0);

            EXPECT_THROW(service.removeStudent(kStudentId), std::domain_error);
        }

        TEST_F(StudentLifecycleServiceTest, ARecordedEvaluationBlocksStudentAndEnrollmentRemoval) {
            EXPECT_CALL(students, exists(kStudentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kStudentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, removeEmptyForStudent(_)).Times(0);
            EXPECT_CALL(students, remove(_)).Times(0);

            EXPECT_THROW(service.removeStudent(kStudentId), std::domain_error);
        }

        TEST_F(StudentLifecycleServiceTest, RemovesEmptyEnrollmentsBeforeStudent) {
            EXPECT_CALL(students, exists(kStudentId)).WillOnce(Return(true));
            EXPECT_CALL(assessments, hasEvaluationsFor(kStudentId)).WillOnce(Return(false));
            {
                InSequence cleanup;
                EXPECT_CALL(assessments, removeEmptyForStudent(kStudentId));
                EXPECT_CALL(students, remove(kStudentId));
            }

            service.removeStudent(kStudentId);
        }
    }
}
