#include "add_rubric.hpp"

namespace pos::application::rubric {
    AddRubricResult AddRubric::execute(AddRubricRequest request) {
        const domain::Name name(std::move(request.name));
        const domain::MaxTotalScore max_score(request.max_total_score);

        const auto transaction = m_transactions.begin();

        const auto id = transaction->rubrics().nextId();
        transaction->rubrics().add(domain::Rubric(id, name, max_score));

        transaction->commit();
        return AddRubricResult{.rubric_id = id.value};
    }
}