#pragma once
#include <optional>

#include "student_assessment.hpp"
#include "../scores.hpp"
#include "../ids.hpp"

namespace pos::domain {
    class StudentAssessmentRepository {
    public:
        virtual ~StudentAssessmentRepository() = default;

        [[nodiscard]] virtual bool hasEvaluationsFor(RubricId rubric_id, CriterionId criterion_id) const = 0;
        [[nodiscard]] virtual bool hasEvaluationsFor(StudentId student_id) const = 0;
        [[nodiscard]] virtual bool hasEvaluationsFor(RubricId rubric_id) const = 0;
        [[nodiscard]] virtual bool hasEvaluationsFor(StudentAssessmentId assessment_id) const = 0;
        [[nodiscard]] virtual std::optional<EvaluationScore> highestScoreFor(RubricId rubric_id, CriterionId criterion_id) const = 0;
        [[nodiscard]] virtual bool exists(StudentAssessmentId id) const = 0;
        [[nodiscard]] virtual std::optional<StudentAssessment> findById(StudentAssessmentId id) const = 0;
        // [[nodiscard]] virtual std::vector<StudentAssessment> findByStudentId(StudentId student_id) const = 0;
        [[nodiscard]] virtual std::vector<StudentAssessment> findAllByRubricId(RubricId rubric_id) const = 0;

        virtual void removeEmptyForStudent(StudentId student_id) = 0;
        virtual void removeEmptyForRubric(RubricId rubric_id) = 0;

        virtual void add(const StudentAssessment& assessment) = 0;
        virtual void remove(const StudentAssessmentId& id) = 0;
        virtual void update(const StudentAssessment& assessment) = 0;
    };
}
