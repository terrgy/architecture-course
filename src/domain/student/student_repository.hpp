#pragma once

#include <optional>
#include <vector>
#include <map>

#include "../ids.hpp"
#include "student.hpp"

namespace pos::domain {
    class StudentRepository {
    public:
        virtual ~StudentRepository() = default;

        [[nodiscard]] virtual StudentId nextId() = 0;
        [[nodiscard]] virtual bool exists(StudentId id) const = 0;
        [[nodiscard]] virtual std::optional<Student> findById(StudentId id) const = 0;
        [[nodiscard]] virtual std::vector<Student> findAll() const = 0;
        [[nodiscard]] virtual std::map<StudentId, Student> findAllByIds(const std::vector<StudentId>& ids) const = 0;

        virtual void add(const Student& student) = 0;
        virtual void remove(StudentId id) = 0;
        virtual void update(const Student& student) = 0;
    };
}
