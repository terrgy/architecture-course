#include "add_rubric.hpp"

namespace pos::application::rubric {
    AddRubricResult AddRubric::execute(AddRubricRequest request) {
        const domain::Name name(std::move(request.name));
        auto fraction = makeFractionStrategy(FractionSettings{request.fraction_method, {}});
        auto scale = makeGradingScale(ScaleSettings{
            request.scale_method, request.max_total_score, request.minimum, request.rounding});

        const auto transaction = m_transactions.begin();

        const auto id = transaction->rubrics().nextId();
        transaction->rubrics().add(domain::Rubric(id, name, std::move(fraction), std::move(scale)));

        transaction->commit();
        return AddRubricResult{.rubric_id = id.value};
    }
}