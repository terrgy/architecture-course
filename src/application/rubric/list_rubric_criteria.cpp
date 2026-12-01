#include "list_rubric_criteria.hpp"
#include "../../domain/total/weighted_average_strategy.hpp"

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
            const auto* weighted = dynamic_cast<const domain::WeightedAverageStrategy*>(&rubric->fractionStrategy());
            const auto weight = weighted ? std::optional{weighted->weights().at(criterion.getId()).getValue()} : std::nullopt;
            result.emplace_back(
                rubric_id.value,
                criterion.getId().value,
                criterion.getName().getValue(),
                criterion.getMaxScore().getValue(),
                weight
            );
        }
        return ListRubricCriteriaResult{std::move(result)};
    }
}
