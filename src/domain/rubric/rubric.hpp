#pragma once
#include <map>
#include <vector>
#include "../ids.hpp"
#include "criterion.hpp"
#include "../total/fraction_strategy.hpp"
#include "../total/total_scale.hpp"
#include "../total/strategy_value.hpp"

namespace pos::domain {
    struct RubricState {
        RubricId id;
        Name name;
        std::vector<Criterion> criteria;
        StrategyValue<FractionStrategy> fractionStrategy;
        StrategyValue<TotalScale> totalScale;
    };

    class Rubric {
    public:
        Rubric(RubricId id, const Name& name, StrategyValue<FractionStrategy> fractionStrategy,
               StrategyValue<TotalScale> totalScale);
        explicit Rubric(const RubricState& state);
        Rubric(const Rubric&) = default;
        Rubric& operator=(const Rubric& other);

        [[nodiscard]] const Name& getName() const { return m_name; }
        [[nodiscard]] const RubricId& getId() const { return m_id; }
        [[nodiscard]] RubricState getState() const;
        [[nodiscard]] const Criterion* findCriterion(CriterionId id) const;
        [[nodiscard]] std::vector<Criterion> getCriteria() const;
        [[nodiscard]] const FractionStrategy& fractionStrategy() const { return m_fraction.get(); }
        [[nodiscard]] const TotalScale& totalScale() const { return m_scale.get(); }

        void addCriterion(Criterion criterion, StrategyValue<FractionStrategy> resultingStrategy);
        void renameCriterion(CriterionId id, const Name& name);
        void rename(const Name& name) { m_name = name; }
        void changeFractionStrategy(StrategyValue<FractionStrategy> replacement);
        void changeTotalScale(StrategyValue<TotalScale> replacement);

    private:
        Criterion* findMutableCriterion(CriterionId id);
        static Criterion& validateCriterion(Criterion* criterion);
        void changeCriterionMaximum(CriterionId id, MaxCriterionScore maximum);
        void removeCriterion(CriterionId id, StrategyValue<FractionStrategy> resultingStrategy);
        friend class CriterionChangesService;

        RubricId m_id;
        Name m_name;
        std::map<CriterionId, Criterion> m_criteria;
        StrategyValue<FractionStrategy> m_fraction;
        StrategyValue<TotalScale> m_scale;
    };
}
