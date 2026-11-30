#include "rename_criterion.hpp"


namespace pos::application::rubric {
    void RenameCriterion::execute(RenameCriterionRequest request) {
        const domain::Name new_name(std::move(request.new_name));

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }
        rubric->renameCriterion(domain::CriterionId(request.criterion_id), new_name);
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}