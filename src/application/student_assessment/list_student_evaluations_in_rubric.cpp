#include "list_student_evaluations_in_rubric.hpp"

namespace pos::application::student_assessment {
    ListStudentEvaluationsInRubricResult ListStudentEvaluationsInRubric::execute(
        ListStudentEvaluationsInRubricRequest request) {
        const auto transaction = m_transactions.begin();

        auto student = transaction->students().findById(domain::StudentId(request.student_id));
        if (!student) {
            throw std::domain_error("Student not found");
        }

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric.has_value()) {
            throw std::domain_error("Rubric not found");
        }

        auto assessment = transaction->assessments().findById(domain::StudentAssessmentId(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id))
        );
        if (!assessment.has_value()) {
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
