#pragma once

#include "student/student_repository.hpp"

namespace pos::infrastructure::repo::sqlite {
    class Connection;

    class SqliteStudentRepository final : public domain::StudentRepository {
    public:
        explicit SqliteStudentRepository(Connection& connection);

        domain::StudentId nextId() override;
        bool exists(domain::StudentId id) const override;
        std::optional<domain::Student> findById(domain::StudentId id) const override;
        std::vector<domain::Student> findAll() const override;
        std::map<domain::StudentId, domain::Student> findAllByIds(
            const std::vector<domain::StudentId>& ids) const override;
        void add(const domain::Student& student) override;
        void remove(domain::StudentId id) override;
        void update(const domain::Student& student) override;

    private:
        Connection& m_connection;
    };
}
