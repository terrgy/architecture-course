#include "rubric_lifecycle_service.hpp"

#include <stdexcept>

namespace pos::domain {
    RubricId RubricLifecycleService::registerRubric(const Name& name, MaxTotalScore max_score) const {
        const RubricId id = m_rubric_repo.nextId();
        m_rubric_repo.add(Rubric{id, name, max_score});
        return id;
    }

    void RubricLifecycleService::removeRubric(RubricId id) const {
        if (!m_rubric_repo.exists(id)) {
            throw std::domain_error("Rubric not found");
        }

        if (m_assessment_repo.hasEvaluationsFor(id)) {
            throw std::domain_error("Rubric has evaluations");
        }

        m_assessment_repo.removeEmptyForRubric(id);
        m_rubric_repo.remove(id);
    }
}
