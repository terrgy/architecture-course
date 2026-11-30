#include "cancel_evaluation.hpp"

namespace pos::application::student_assessment {
    void CancelEvaluation::execute(CancelEvaluationRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );
        const domain::CriterionId criterion_id{request.criterion_id};

        const auto transaction = m_transactions.begin();

        auto student = transaction->students().findById(domain::StudentId(request.student_id));
        if (!student) {
            throw std::domain_error("Student not found");
        }

        auto rubric = transaction->rubrics().findById(domain::RubricId{request.rubric_id});
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        auto assessment = transaction->assessments().findById(assessment_id);
        if (!assessment) {
            throw std::domain_error("Student is not enrolled in the rubric");
        }

        assessment->cancelEvaluation(*rubric, criterion_id);
        transaction->assessments().update(*assessment);

        transaction->commit();
    }
}
