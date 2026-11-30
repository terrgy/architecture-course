#pragma once

#include <gmock/gmock.h>

#include "student_assessment/student_assessment_repository.hpp"

namespace pos::domain::test {
    class MockStudentAssessmentRepository : public StudentAssessmentRepository {
    public:
        MOCK_METHOD(bool, hasEvaluationsFor, (RubricId, CriterionId), (const, override));
        MOCK_METHOD(bool, hasEvaluationsFor, (StudentId), (const, override));
        MOCK_METHOD(bool, hasEvaluationsFor, (RubricId), (const, override));
        MOCK_METHOD(bool, hasEvaluationsFor, (StudentAssessmentId), (const, override));
        MOCK_METHOD(std::optional<EvaluationScore>, highestScoreFor,
                    (RubricId, CriterionId), (const, override));
        MOCK_METHOD(bool, exists, (StudentAssessmentId), (const, override));
        MOCK_METHOD(std::optional<StudentAssessment>, findById,
                    (StudentAssessmentId), (const, override));
        MOCK_METHOD(std::vector<StudentAssessment>, findAllByRubricId,
                    (RubricId), (const, override));
        MOCK_METHOD(void, removeEmptyForStudent, (StudentId), (override));
        MOCK_METHOD(void, removeEmptyForRubric, (RubricId), (override));
        MOCK_METHOD(void, add, (const StudentAssessment&), (override));
        MOCK_METHOD(void, remove, (const StudentAssessmentId&), (override));
        MOCK_METHOD(void, update, (const StudentAssessment&), (override));
    };
}
