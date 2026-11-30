#include "cancel_evaluation.hpp"
#include "load_assessment_context.hpp"

namespace pos::application::student_assessment {
    void CancelEvaluation::execute(CancelEvaluationRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );
        const domain::CriterionId criterion_id{request.criterion_id};

        const auto transaction = m_transactions.begin();

        auto [rubric, assessment] = loadAssessmentContext(*transaction, assessment_id);

        assessment.cancelEvaluation(rubric, criterion_id);
        transaction->assessments().update(assessment);

        transaction->commit();
    }
}
