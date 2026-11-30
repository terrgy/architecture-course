#pragma once

#include <optional>
#include <vector>

#include "rubric.hpp"

namespace pos::domain {
    class RubricRepository {
    public:
        virtual ~RubricRepository() = default;

        [[nodiscard]] virtual RubricId nextId() = 0;
        [[nodiscard]] virtual CriterionId nextCriterionId(RubricId rubric_id) = 0;
        [[nodiscard]] virtual bool exists(RubricId id) const = 0;
        [[nodiscard]] virtual std::optional<Rubric> findById(RubricId id) const = 0;
        [[nodiscard]] virtual std::vector<Rubric> findAll() const = 0;

        virtual void add(const Rubric& rubric) = 0;
        virtual void remove(RubricId id) = 0;
        virtual void update(const Rubric& rubric) = 0;
    };
}