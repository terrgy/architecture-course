#pragma once

#include "../ids.hpp"
#include "student.hpp"

namespace pos::domain {
    class StudentRepository {
    public:
        virtual ~StudentRepository() = default;

        [[nodiscard]] virtual StudentId nextId() = 0;
        [[nodiscard]] virtual bool exists(StudentId id) const = 0;

        virtual void add(const Student& student) = 0;
        virtual void remove(StudentId id) = 0;
    };
}
