#include "configure_rubric_calculation.hpp"

namespace pos::application::rubric {
    void ConfigureRubricCalculation::execute(ConfigureRubricCalculationRequest request) {
        if (!request.fraction && !request.scale) throw std::invalid_argument("Choose a fraction method or grading scale");
        auto fraction = request.fraction ? std::optional{makeFractionStrategy(*request.fraction)} : std::nullopt;
        auto scale = request.scale ? std::optional{makeGradingScale(*request.scale)} : std::nullopt;
        const domain::RubricId id{request.rubric_id};
        const auto transaction = m_transactions.begin();
        auto rubric = transaction->rubrics().findById(id);
        if (!rubric) throw std::domain_error("Rubric not found");
        if (fraction) rubric->changeFractionStrategy(std::move(*fraction));
        if (scale) rubric->changeGradingScale(std::move(*scale));
        transaction->rubrics().update(*rubric);
        transaction->commit();
    }
}
