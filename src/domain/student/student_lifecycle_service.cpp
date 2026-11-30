#include <stdexcept>

#include "student_lifecycle_service.hpp"
#include "student.hpp"

namespace pos::domain {
    StudentId StudentLifecycleService::registerStudent(const Name& name) const {
        const StudentId id = m_students_repo.nextId();
        m_students_repo.add(Student{id, name});
        return id;
    }

    void StudentLifecycleService::removeStudent(StudentId id) const {
        if (!m_students_repo.exists(id)) {
            throw std::domain_error("Student not found");
        }

        if (m_assessment_repo.hasEvaluationsFor(id)) {
            throw std::domain_error("Student has evaluations");
        }

        m_assessment_repo.removeEmptyForStudent(id);
        m_students_repo.remove(id);
    }
}
