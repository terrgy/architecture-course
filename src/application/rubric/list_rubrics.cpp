#include "list_rubrics.hpp"

namespace pos::application::rubric {
    ListRubricsResult ListRubrics::execute() {
        const auto transaction = m_transactions.begin();

        auto rubrics = transaction->rubrics().findAll();

        std::vector<RubricSummary> result;
        for (const auto& rubric : rubrics) {
            result.emplace_back(rubric.getId().value, rubric.getName().getValue(), rubric.totalScale().maximum().getValue(),
                toSettings(rubric.fractionStrategy()), toSettings(rubric.totalScale()));
        }
        return ListRubricsResult{std::move(result)};
    }
}
