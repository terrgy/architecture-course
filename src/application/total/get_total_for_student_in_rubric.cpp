#include "get_total_for_student_in_rubric.hpp"

#include "../../domain/total/total_calculator.hpp"

namespace pos::application::total {
    GetTotalForStudentInRubricResult GetTotalForStudentInRubric::execute(GetTotalForStudentInRubricRequest request) {
        const domain::StudentAssessmentId assessment_id(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id)
        );

        const auto transaction = m_transactions.begin();

        auto student = transaction->students().findById(assessment_id.student_id);
        if (!student) {
            throw std::domain_error("Student not found");
        }

        auto rubric = transaction->rubrics().findById(assessment_id.rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        auto assessment = transaction->assessments().findById(assessment_id);
        if (!assessment) {
            throw std::domain_error("Student is not enrolled in the rubric");
        }

        auto total = domain::TotalCalculator::calculateTotalScore(*rubric, *assessment);
        auto total_scores = total.has_value()
                                ? std::optional{
                                    TotalScores{
                                        .total_score = total->getScore().getValue(),
                                        .max_total_score = total->getMaxTotalScore().getValue()
                                    }
                                }
                                : std::nullopt;

        return GetTotalForStudentInRubricResult{
            .total = TotalSummary{
                .student_id = assessment_id.student_id.value,
                .student_name = student->getName().getValue(),
                .rubric_id = assessment_id.rubric_id.value,
                .rubric_name = rubric->getName().getValue(),
                .total_scores = total_scores
            }
        };
    }
}
