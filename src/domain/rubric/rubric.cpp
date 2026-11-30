#include <utility>
#include <stdexcept>

#include "rubric.hpp"

namespace pos::domain {
    Rubric::Rubric(const RubricState &rubric_state) : m_id(rubric_state.id), m_name(rubric_state.name),
                                                      m_max_score(rubric_state.max_total_score),
                                                      m_next_criterion_id(rubric_state.next_criterion_id) {
        if (!rubric_state.criteria.empty()) {
            auto max_criterion_id = CriterionId{0};
            for (const auto &criterion: rubric_state.criteria) {
                if (m_criteria.contains(criterion.getId())) {
                    throw std::invalid_argument("Duplicate criterion ID in RubricState");
                }
                m_criteria.emplace(criterion.getId(), criterion);
                if (criterion.getId() > max_criterion_id) {
                    max_criterion_id = criterion.getId();
                }
            }
            if (max_criterion_id >= m_next_criterion_id) {
                throw std::invalid_argument(
                    "Next criterion ID must be greater than the maximum criterion ID in RubricState");
            }
        }
    }

    const Criterion *Rubric::findCriterion(const CriterionId criterion_id) const {
        auto it = m_criteria.find(criterion_id);
        if (it == m_criteria.end()) {
            return nullptr;
        }
        return &it->second;
    }

    CriterionId Rubric::addCriterion(const Name& name, MaxCriterionScore max_score, CriterionWeight weight) {
        if (m_next_criterion_id.value + 1 == 0) { // Check for overflow
            throw std::overflow_error("Cannot add more criteria: maximum number of criteria reached");
        }

        auto criterion_id = CriterionId{m_next_criterion_id.value};
        if (m_criteria.emplace(criterion_id, Criterion(criterion_id, name, max_score, weight)).second) {
            m_next_criterion_id.value++;
            return criterion_id;
        }
        throw std::runtime_error("Failed to add criterion: ID already exists");
    }

    void Rubric::renameCriterion(const CriterionId criterion_id, const Name& newName) {
        auto &criterion = validateCriterion(findMutableCriterion(criterion_id));
        criterion.rename(newName);
    }

    void Rubric::changeMaxCriterionScore(const CriterionId criterion_id, const MaxCriterionScore new_max_score) {
        auto &criterion = validateCriterion(findMutableCriterion(criterion_id));
        criterion.changeMaxScore(new_max_score);
    }

    void Rubric::changeCriterionWeight(const CriterionId criterion_id, CriterionWeight new_weight) {
        auto &criterion = validateCriterion(findMutableCriterion(criterion_id));
        criterion.changeWeight(new_weight);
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
