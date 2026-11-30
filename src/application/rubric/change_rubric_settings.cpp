#include "change_rubric_settings.hpp"


namespace pos::application::rubric {
    void ChangeRubricSettings::execute(ChangeRubricSettingsRequest request) {
        const domain::MaxTotalScore new_max_score(request.new_max_score);

        const auto transaction = m_transactions.begin();

        auto rubric = transaction->rubrics().findById(domain::RubricId(request.rubric_id));
        if (!rubric) {
            throw std::domain_error("Rubric not found");
        }
        rubric->changeRubricSettings(new_max_score);
        transaction->rubrics().update(*rubric);

        transaction->commit();
    }
}