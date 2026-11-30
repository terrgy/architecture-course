#pragma once

#include <string>
#include <map>
#include <vector>
#include <cmath>
#include <ranges>

#include "../ids.hpp"
#include "criterion.hpp"


namespace pos::domain {
    struct RubricState {
        RubricId id;
        Name name;
        MaxTotalScore max_total_score;
        std::vector<Criterion> criteria;
    };

    class Rubric {
    public:
        Rubric(RubricId id, const Name& name, MaxTotalScore max_score) : Rubric(RubricState{
            id, name, max_score, {}
        }) {
        }

        explicit Rubric(const RubricState &rubric_state);

        [[nodiscard]] const Name &getName() const {
            return m_name;
        }

        [[nodiscard]] MaxTotalScore getMaxTotalScore() const {
            return m_max_score;
        }

        [[nodiscard]] const RubricId &getId() const {
            return m_id;
        }

        [[nodiscard]] RubricState getState() const;

        [[nodiscard]] const Criterion *findCriterion(CriterionId criterion_id) const;

        [[nodiscard]] std::vector<Criterion> getCriteria() const;

        void addCriterion(CriterionId criterion_id, const Name& name, MaxCriterionScore max_score, CriterionWeight weight);

        void renameCriterion(CriterionId criterion_id, const Name& newName);

        void rename(const Name& newName) {
            m_name = newName;
        }

        void changeRubricSettings(MaxTotalScore new_max_score) {
            m_max_score = new_max_score;
        }

    private:
        [[nodiscard]] Criterion *findMutableCriterion(CriterionId criterion_id);

        static Criterion &validateCriterion(Criterion *criterion);

        void changeCriterionSettings(CriterionId criterion_id, MaxCriterionScore new_max_score, CriterionWeight new_weight);

        void removeCriterion(CriterionId criterion_id);

        friend class CriterionChangesService;

        RubricId m_id;
        Name m_name;
        MaxTotalScore m_max_score;
        std::map<CriterionId, Criterion> m_criteria;
    };
}
