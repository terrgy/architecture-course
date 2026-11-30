#include "add_criterion.hpp"

namespace pos::application::rubric {
    AddCriterionResult AddCriterion::execute(AddCriterionRequest request) {
        const domain::Name name(std::move(request.name));
        const domain::MaxCriterionScore max_score(request.max_criterion_score);
        const domain::CriterionWeight weight(request.weight);
        const domain::RubricId rubric_id(request.rubric_id);

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }
        auto criterion_id = transaction->rubrics().nextCriterionId(rubric_id);
        rubric->addCriterion(criterion_id, name, max_score, weight);
        transaction->rubrics().update(*rubric);

        transaction->commit();

        return AddCriterionResult{criterion_id.value};
    }
}