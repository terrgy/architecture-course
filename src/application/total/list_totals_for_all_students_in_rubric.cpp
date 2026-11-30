#include "list_totals_for_all_students_in_rubric.hpp"

#include "get_total_for_student_in_rubric.hpp"

#include "../../domain/total/total_calculator.hpp"

namespace pos::application::total {
    ListTotalsForAllStudentsInRubricResult ListTotalsForAllStudentsInRubric::execute(ListTotalsForAllStudentsInRubricRequest request) {
        const domain::RubricId rubric_id(request.rubric_id);

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        auto assessments = transaction->assessments().findAllByRubricId(domain::RubricId(request.rubric_id));

        std::vector<domain::StudentId> student_ids;
        for (const auto& assessment : assessments) {
            student_ids.push_back(assessment.getId().student_id);
        }

        auto students = transaction->students().findAllByIds(student_ids);

        std::vector<TotalSummary> result;
        for (const auto& assessment : assessments) {
            const auto& student_id = assessment.getId().student_id;
            const auto& student = students.at(student_id);

            auto total = domain::TotalCalculator::calculateTotalScore(*rubric, assessment);
            auto total_scores = total.has_value()
                                ? std::optional{
                                    TotalScores{
                                        .total_score = total->getScore().getValue(),
                                        .max_total_score = total->getMaxTotalScore().getValue()
                                    }
                                }
            : std::nullopt;

            result.push_back(TotalSummary{
                .student_id = student_id.value,
                .student_name = student.getName().getValue(),
                .rubric_id = rubric->getId().value,
                .rubric_name = rubric->getName().getValue(),
                .total_scores = total_scores
            });
        }

        return ListTotalsForAllStudentsInRubricResult{.totals = std::move(result)};
    }
}