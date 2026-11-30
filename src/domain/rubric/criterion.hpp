#pragma once

#include "../ids.hpp"
#include "../scores.hpp"
#include "../name.hpp"
#include "criterion_weight.hpp"

namespace pos::domain {
    class Criterion {
    public:
        Criterion(const CriterionId id, const Name& name, const MaxCriterionScore max_score,
                         const CriterionWeight weight)
        : m_id(id), m_name(name), m_max_score(max_score), m_weight(weight) {
        }

        [[nodiscard]] const Name &getName() const {
            return m_name;
        }

        [[nodiscard]] MaxCriterionScore getMaxScore() const {
            return m_max_score;
        }

        [[nodiscard]] CriterionId getId() const {
            return m_id;
        }

        [[nodiscard]] CriterionWeight getWeight() const {
            return m_weight;
        }

        void rename(const Name& newName) {
            m_name = newName;
        }

        void changeMaxScore(MaxCriterionScore new_max_score) {
            m_max_score = new_max_score;
        }

        void changeWeight(CriterionWeight new_weight) {
            m_weight = new_weight;
        }

    private:
        CriterionId m_id;
        Name m_name;
        MaxCriterionScore m_max_score;
        CriterionWeight m_weight;
    };
}
