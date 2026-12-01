#include "remove_criterion.hpp"
#include "criterion_calculation.hpp"

#include "../../domain/rubric/criterion_changes_service.hpp"

namespace pos::application::rubric {
    void RemoveCriterion::execute(RemoveCriterionRequest request) {
        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }

        domain::CriterionChangesService service{
            transaction->assessments()
        };
        const domain::CriterionId id{request.criterion_id};
        auto strategy = calculationAfterCriterionRemoval(rubric->fractionStrategy(), id);
        service.remove(*rubric, id, std::move(strategy));
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}