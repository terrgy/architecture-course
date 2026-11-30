#include "list_rubric_criteria.hpp"

namespace pos::application::rubric {
    ListRubricCriteriaResult ListRubricCriteria::execute(ListRubricCriteriaRequest request) {
        domain::RubricId rubric_id{request.rubric_id};

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        const auto criteria = rubric->getCriteria();

        std::vector<RubricCriterionSummary> result;
        for (const auto& criterion : criteria) {
            result.emplace_back(
                rubric_id.value,
                criterion.getId().value,
                criterion.getName().getValue(),
                criterion.getMaxScore().getValue(),
                criterion.getWeight().getValue()
            );
        }
        return ListRubricCriteriaResult{std::move(result)};
    }
}
