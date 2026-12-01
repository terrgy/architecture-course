#include "add_criterion.hpp"
#include "criterion_calculation.hpp"

namespace pos::application::rubric {
    AddCriterionResult AddCriterion::execute(AddCriterionRequest request) {
        const domain::Name name(std::move(request.name));
        const domain::MaxCriterionScore max_score(request.max_criterion_score);
        const auto weight = request.weight ? std::optional{domain::CriterionWeight{*request.weight}} : std::nullopt;
        const domain::RubricId rubric_id(request.rubric_id);

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(rubric_id);
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }
        auto criterion_id = transaction->rubrics().nextCriterionId(rubric_id);
        auto strategy = configureCriterionCalculation(rubric->fractionStrategy(), criterion_id, weight);
        rubric->addCriterion(domain::Criterion{criterion_id, name, max_score}, std::move(strategy));
        transaction->rubrics().update(*rubric);

        transaction->commit();

        return AddCriterionResult{criterion_id.value};
    }
}