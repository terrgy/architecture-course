#pragma once

#include "../ids.hpp"
#include "../scores.hpp"
#include "../name.hpp"

namespace pos::domain {
    class Criterion {
    public:
        Criterion(const CriterionId id, const Name& name, const MaxCriterionScore max_score)
        : m_id(id), m_name(name), m_max_score(max_score) {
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

        void rename(const Name& newName) {
            m_name = newName;
        }

    private:
        void changeSettings(MaxCriterionScore new_max_score) {
            m_max_score = new_max_score;
        }

        friend class Rubric;

        CriterionId m_id;
        Name m_name;
        MaxCriterionScore m_max_score;
    };
}
