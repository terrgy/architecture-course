#pragma once

#include <gmock/gmock.h>

#include "rubric/rubric_repository.hpp"

namespace pos::domain::test {
    class MockRubricRepository : public RubricRepository {
    public:
        MOCK_METHOD(RubricId, nextId, (), (override));
        MOCK_METHOD(CriterionId, nextCriterionId, (RubricId), (override));
        MOCK_METHOD(bool, exists, (RubricId), (const, override));
        MOCK_METHOD(std::optional<Rubric>, findById, (RubricId), (const, override));
        MOCK_METHOD(std::vector<Rubric>, findAll, (), (const, override));
        MOCK_METHOD(void, add, (const Rubric&), (override));
        MOCK_METHOD(void, remove, (RubricId), (override));
        MOCK_METHOD(void, update, (const Rubric&), (override));
    };
}
