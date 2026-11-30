#pragma once

#include <string>
#include <map>
#include <vector>
#include <cmath>

#include "../ids.hpp"
#include "criterion.hpp"


namespace pos::domain {
    struct RubricState {
        RubricId id;
        Name name;
        MaxTotalScore max_total_score;
        CriterionId next_criterion_id;
        std::vector<Criterion> criteria;
    };

    class Rubric {
    public:
        Rubric(RubricId id, const Name& name, MaxTotalScore max_score) : Rubric(RubricState{
            id, name, max_score, CriterionId{0}, {}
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

        [[nodiscard]] const Criterion *findCriterion(CriterionId criterion_id) const;

        CriterionId addCriterion(const Name& name, MaxCriterionScore max_score, CriterionWeight weight);

        void renameCriterion(CriterionId criterion_id, const Name& newName);

        void changeMaxCriterionScore(CriterionId criterion_id, MaxCriterionScore new_max_score);

        void changeCriterionWeight(CriterionId criterion_id, CriterionWeight new_weight);

        void removeCriterion(CriterionId criterion_id);

        void rename(const Name& newName) {
            m_name = newName;
        }

        void changeMaxScore(MaxTotalScore new_max_score) {
            m_max_score = new_max_score;
        }

    private:
        [[nodiscard]] Criterion *findMutableCriterion(CriterionId criterion_id);

        static Criterion &validateCriterion(Criterion *criterion);

        RubricId m_id;
        Name m_name;
        MaxTotalScore m_max_score;
        std::map<CriterionId, Criterion> m_criteria;
        CriterionId m_next_criterion_id;
    };
}
