#pragma once

#include <string>

#include "../ids.hpp"
#include "../name.hpp"

namespace pos::domain {
    class Student {
    public:
        Student(const StudentId& id, const Name& name) : m_id(id), m_name(name) {}

        [[nodiscard]] const StudentId &getId() const {
            return m_id;
        }

        [[nodiscard]] const Name &getName() const {
            return m_name;
        }

        void changeName(const Name& newName) {
            m_name = newName;
        }

    private:
        StudentId m_id;
        Name m_name;
    };
}
