#include "list_student_evaluations_in_rubric.hpp"

namespace pos::application::student_assessment {
    ListStudentEvaluationsInRubricResult ListStudentEvaluationsInRubric::execute(
        ListStudentEvaluationsInRubricRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );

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

        const auto criteria = rubric->getCriteria();
        std::vector<EvaluationSummary> result;
        for (const auto &criterion: criteria) {
            const auto evaluation = assessment->getEvaluation(*rubric, criterion.getId());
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
