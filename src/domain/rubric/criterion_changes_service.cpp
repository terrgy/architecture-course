#include "criterion_changes_service.hpp"

namespace pos::domain {
    void CriterionChangesService::changeMaximum(Rubric &rubric, CriterionId id, MaxCriterionScore new_max_score) const {
        const auto highest = m_assessments.highestScoreFor(rubric.getId(), id);

        if (highest && highest->getValue() > new_max_score.getValue()) {
            throw std::domain_error("New maximum is below a recorded score");
        }

        rubric.changeCriterionMaximum(id, new_max_score);
    }

    void CriterionChangesService::remove(Rubric &rubric, CriterionId id, StrategyValue<FractionStrategy> resultingStrategy) const {
        if (m_assessments.hasEvaluationsFor(rubric.getId(), id)) {
            throw std::domain_error("Criterion has recorded evaluations");
        }

        rubric.removeCriterion(id, std::move(resultingStrategy));
    }
}
