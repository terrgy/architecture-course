#pragma once
#include <optional>

#include "../scores.hpp"
#include "../ids.hpp"

namespace pos::domain {
    class StudentAssessmentRepository {
    public:
        virtual ~StudentAssessmentRepository() = default;

        [[nodiscard]] virtual bool hasEvaluationFor(RubricId rubric_id, CriterionId criterion_id) const = 0;
        [[nodiscard]] virtual bool hasEvaluationFor(StudentId student_id) const = 0;
        [[nodiscard]] virtual std::optional<EvaluationScore> highestScoreFor(RubricId rubric_id, CriterionId criterion_id) const = 0;
    };
}
