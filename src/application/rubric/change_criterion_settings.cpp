#include "change_criterion_settings.hpp"

#include "../../domain/rubric/criterion_changes_service.hpp"

namespace pos::application::rubric {
    void ChangeCriterionSettings::execute(ChangeCriterionSettingsRequest request) {
        const domain::MaxCriterionScore new_max_criterion_score(request.new_max_criterion_score);
        const domain::CriterionWeight new_weight(request.new_weight);

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        domain::CriterionChangesService service{
            transaction->assessments()
        };
        service.changeSettings(*rubric, domain::CriterionId(request.criterion_id), new_max_criterion_score, new_weight);
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}