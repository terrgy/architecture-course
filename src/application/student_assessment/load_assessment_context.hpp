#pragma once

#include "../../domain/rubric/rubric.hpp"
#include "../../domain/student_assessment/student_assessment.hpp"
#include "../transaction.hpp"

namespace pos::application::student_assessment {

    struct AssessmentContext {
        domain::Rubric rubric;
        domain::StudentAssessment assessment;
    };

    [[nodiscard]] inline AssessmentContext loadAssessmentContext(
        Transaction& transaction, const domain::StudentAssessmentId id
    ) {
        auto assessment = transaction.assessments().findById(id);
        if (!assessment && !transaction.students().exists(id.student_id)) {
            throw std::domain_error("Student not found");
        }

        auto rubric = transaction.rubrics().findById(id.rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        if (!assessment) {
            throw std::domain_error("Student is not enrolled in the rubric");
        }

        return {.rubric = std::move(*rubric), .assessment = std::move(*assessment)};
    }

}