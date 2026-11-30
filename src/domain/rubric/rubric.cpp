#include <utility>
#include <stdexcept>

#include "rubric.hpp"

namespace pos::domain {
    Rubric::Rubric(const RubricState &rubric_state) : m_id(rubric_state.id), m_name(rubric_state.name),
                                                      m_max_score(rubric_state.max_total_score) {
        for (const auto &criterion: rubric_state.criteria) {
            if (m_criteria.contains(criterion.getId())) {
                throw std::invalid_argument("Duplicate criterion ID in RubricState");
            }
            m_criteria.emplace(criterion.getId(), criterion);
        }
    }

    RubricState Rubric::getState() const {
        return RubricState{
            .id = m_id,
            .name = m_name,
            .max_total_score = m_max_score,
            .criteria = std::move(getCriteria())
        };
    }

    const Criterion *Rubric::findCriterion(const CriterionId criterion_id) const {
        auto it = m_criteria.find(criterion_id);
        if (it == m_criteria.end()) {
            return nullptr;
        }
        return &it->second;
    }

    std::vector<Criterion> Rubric::getCriteria() const {
        std::vector<Criterion> criteria;
        for (const auto &criterion: m_criteria | std::views::values) {
            criteria.push_back(criterion);
        }
        return criteria;
    }

    void Rubric::addCriterion(CriterionId criterion_id, const Name& name, MaxCriterionScore max_score, CriterionWeight weight) {
        if (!m_criteria.emplace(criterion_id, Criterion(criterion_id, name, max_score, weight)).second) {
            throw std::runtime_error("Failed to add criterion: ID already exists");
        }
    }

    void Rubric::renameCriterion(const CriterionId criterion_id, const Name& newName) {
        auto &criterion = validateCriterion(findMutableCriterion(criterion_id));
        criterion.rename(newName);
    }

    void Rubric::changeCriterionSettings(CriterionId criterion_id, MaxCriterionScore new_max_score, CriterionWeight new_weight) {;
        auto &criterion = validateCriterion(findMutableCriterion(criterion_id));
        criterion.changeSettings(new_max_score, new_weight);
    }

    void Rubric::removeCriterion(const CriterionId criterion_id) {
        validateCriterion(findMutableCriterion(criterion_id));
        m_criteria.erase(criterion_id);
    }

    Criterion *Rubric::findMutableCriterion(const CriterionId criterion_id) {
        auto it = m_criteria.find(criterion_id);
        if (it == m_criteria.end()) {
            return nullptr;
        }
        return &it->second;
    }

    Criterion &Rubric::validateCriterion(Criterion *criterion) {
        if (!criterion) {
            throw std::invalid_argument("Criterion does not exist");
        }
        return *criterion;
    }
}
