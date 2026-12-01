#include "rubric.hpp"
#include <algorithm>
#include <ranges>
#include <stdexcept>
#include <utility>

namespace pos::domain {
    Rubric::Rubric(RubricId id, const Name& name, StrategyValue<FractionStrategy> fractionStrategy,
                   StrategyValue<GradingScale> gradingScale)
        : m_id(id), m_name(name), m_fraction(std::move(fractionStrategy)), m_scale(std::move(gradingScale)) {
        m_fraction.get().validateFor({});
        (void)m_scale.get();
    }

    Rubric::Rubric(const RubricState& state)
        : m_id(state.id), m_name(state.name), m_fraction(state.fractionStrategy), m_scale(state.gradingScale) {
        for (const auto& criterion : state.criteria) {
            if (!m_criteria.emplace(criterion.getId(), criterion).second) {
                throw std::invalid_argument("Duplicate criterion ID in RubricState");
            }
        }
        m_fraction.get().validateFor(state.criteria);
    }

    Rubric& Rubric::operator=(const Rubric& other) {
        if (this != &other) {
            Rubric copy(other);
            m_name = copy.m_name;
            m_id = copy.m_id;
            m_criteria.swap(copy.m_criteria);
            std::swap(m_fraction, copy.m_fraction);
            std::swap(m_scale, copy.m_scale);
        }
        return *this;
    }

    RubricState Rubric::getState() const {
        return {m_id, m_name, getCriteria(), m_fraction, m_scale};
    }

    void Rubric::changeFractionStrategy(StrategyValue<FractionStrategy> replacement) {
        replacement.get().validateFor(getCriteria());
        m_fraction = std::move(replacement);
    }

    void Rubric::changeGradingScale(StrategyValue<GradingScale> replacement) {
        (void)replacement.get();
        m_scale = std::move(replacement);
    }

    const Criterion* Rubric::findCriterion(CriterionId id) const {
        const auto it = m_criteria.find(id);
        return it == m_criteria.end() ? nullptr : &it->second;
    }

    std::vector<Criterion> Rubric::getCriteria() const {
        std::vector<Criterion> criteria;
        criteria.reserve(m_criteria.size());
        for (const auto& criterion : m_criteria | std::views::values) criteria.push_back(criterion);
        return criteria;
    }

    void Rubric::addCriterion(Criterion criterion, StrategyValue<FractionStrategy> resultingStrategy) {
        if (m_criteria.contains(criterion.getId())) {
            throw std::runtime_error("Failed to add criterion: ID already exists");
        }
        auto proposed = getCriteria();
        proposed.push_back(criterion);
        resultingStrategy.get().validateFor(proposed);
        m_criteria.emplace(criterion.getId(), criterion);
        m_fraction = std::move(resultingStrategy);
    }

    void Rubric::renameCriterion(CriterionId id, const Name& name) {
        auto& criterion = validateCriterion(findMutableCriterion(id));
        auto proposed = getCriteria();
        for (auto& entry : proposed) if (entry.getId() == id) entry.rename(name);
        m_fraction.get().validateFor(proposed);
        criterion.rename(name);
    }

    void Rubric::changeCriterionMaximum(CriterionId id, MaxCriterionScore maximum) {
        auto& criterion = validateCriterion(findMutableCriterion(id));
        auto proposed = getCriteria();
        for (auto& entry : proposed) if (entry.getId() == id) entry.changeSettings(maximum);
        m_fraction.get().validateFor(proposed);
        criterion.changeSettings(maximum);
    }

    void Rubric::removeCriterion(CriterionId id, StrategyValue<FractionStrategy> resultingStrategy) {
        validateCriterion(findMutableCriterion(id));
        auto proposed = getCriteria();
        std::erase_if(proposed, [id](const Criterion& criterion) { return criterion.getId() == id; });
        resultingStrategy.get().validateFor(proposed);
        m_criteria.erase(id);
        m_fraction = std::move(resultingStrategy);
    }

    Criterion* Rubric::findMutableCriterion(CriterionId id) {
        const auto it = m_criteria.find(id);
        return it == m_criteria.end() ? nullptr : &it->second;
    }
    Criterion& Rubric::validateCriterion(Criterion* criterion) {
        if (!criterion) throw std::invalid_argument("Criterion does not exist");
        return *criterion;
    }
}
