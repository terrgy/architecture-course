#include "correct_evaluation.hpp"

namespace pos::application::student_assessment {
    void CorrectEvaluation::execute(CorrectEvaluationRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );
        const domain::CriterionId criterion_id{request.criterion_id};
        const domain::EvaluationScore score{request.score};

        const auto transaction = m_transactions.begin();

        auto assessment = transaction->assessments().findById(assessment_id);

        if (!assessment && !transaction->students().exists(assessment_id.student_id)) {
            throw std::domain_error("Student not found");
        }

        auto rubric = transaction->rubrics().findById(assessment_id.rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        if (!assessment) {
            throw std::domain_error("Student is not enrolled in the rubric");
        }

        assessment->correctEvaluation(*rubric, criterion_id, score);
        transaction->assessments().update(*assessment);

        transaction->commit();
    }
}