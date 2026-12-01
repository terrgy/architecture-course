#include "change_criterion_settings.hpp"
#include "criterion_calculation.hpp"

#include "../../domain/rubric/criterion_changes_service.hpp"

namespace pos::application::rubric {
    void ChangeCriterionSettings::execute(ChangeCriterionSettingsRequest request) {
        const domain::MaxCriterionScore new_max_criterion_score(request.new_max_criterion_score);
        const auto new_weight = request.new_weight ? std::optional{domain::CriterionWeight{*request.new_weight}} : std::nullopt;

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        domain::CriterionChangesService service{
            transaction->assessments()
        };
        const domain::CriterionId id{request.criterion_id};
        auto strategy = configureCriterionCalculation(rubric->fractionStrategy(), id, new_weight);
        service.changeMaximum(*rubric, id, new_max_criterion_score);
        rubric->changeFractionStrategy(std::move(strategy));
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}