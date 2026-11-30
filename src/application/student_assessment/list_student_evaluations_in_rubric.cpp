#include "list_student_evaluations_in_rubric.hpp"
#include "load_assessment_context.hpp"

namespace pos::application::student_assessment {
    ListStudentEvaluationsInRubricResult ListStudentEvaluationsInRubric::execute(
        ListStudentEvaluationsInRubricRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );

        const auto transaction = m_transactions.begin();

        auto [rubric, assessment] = loadAssessmentContext(*transaction, assessment_id);

        const auto criteria = rubric.getCriteria();
        std::vector<EvaluationSummary> result;
        for (const auto &criterion: criteria) {
            const auto evaluation = assessment.getEvaluation(rubric, criterion.getId());
            std::optional<double> score = evaluation.has_value()
                                              ? std::optional<double>(evaluation->getValue())
                                              : std::nullopt;
            result.emplace_back(
                criterion.getId().value,
                criterion.getName().getValue(),
                criterion.getMaxScore().getValue(),
                score
            );
        }

        return ListStudentEvaluationsInRubricResult{std::move(result)};
    }
}
