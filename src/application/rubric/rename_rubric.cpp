#include "rename_rubric.hpp"


namespace pos::application::rubric {
    void RenameRubric::execute(RenameRubricRequest request) {
        const domain::Name new_name(std::move(request.new_name));

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }
        rubric->rename(new_name);
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}