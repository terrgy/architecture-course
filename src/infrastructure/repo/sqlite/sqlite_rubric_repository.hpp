#pragma once

#include "rubric/rubric_repository.hpp"

namespace pos::infrastructure::repo::sqlite {
    class Connection;

    class SqliteRubricRepository final : public domain::RubricRepository {
    public:
        explicit SqliteRubricRepository(Connection& connection);

        domain::RubricId nextId() override;
        domain::CriterionId nextCriterionId(domain::RubricId rubric_id) override;
        bool exists(domain::RubricId id) const override;
        std::optional<domain::Rubric> findById(domain::RubricId id) const override;
        std::vector<domain::Rubric> findAll() const override;
        void add(const domain::Rubric& rubric) override;
        void remove(domain::RubricId id) override;
        void update(const domain::Rubric& rubric) override;

    private:
        std::vector<domain::Criterion> readCriteria(domain::RubricId rubric_id) const;
        void saveCriteria(const domain::RubricState& rubric);

        Connection& m_connection;
    };
}
