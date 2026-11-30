#pragma once

#include <gmock/gmock.h>

#include "student/student_repository.hpp"

namespace pos::domain::test {
    class MockStudentRepository : public StudentRepository {
    public:
        MOCK_METHOD(StudentId, nextId, (), (override));
        MOCK_METHOD(bool, exists, (StudentId), (const, override));
        MOCK_METHOD(std::optional<Student>, findById, (StudentId), (const, override));
        MOCK_METHOD(std::vector<Student>, findAll, (), (const, override));
        MOCK_METHOD((std::map<StudentId, Student>), findAllByIds,
                    (const std::vector<StudentId>&), (const, override));
        MOCK_METHOD(void, add, (const Student&), (override));
        MOCK_METHOD(void, remove, (StudentId), (override));
        MOCK_METHOD(void, update, (const Student&), (override));
    };
}
