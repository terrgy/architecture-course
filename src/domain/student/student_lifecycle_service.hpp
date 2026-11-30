#pragma once
#include "student_repository.hpp"
#include "../student_assessment/student_assessment_repository.hpp"
#include "../name.hpp"

namespace pos::domain {
    class StudentLifecycleService {
    public:
        StudentLifecycleService(StudentRepository &student_repo,
                                StudentAssessmentRepository &assessment_repo)
            : m_students_repo(student_repo), m_assessment_repo(assessment_repo) {
        }

        [[nodiscard]] StudentId registerStudent(const Name& name) const;
        void removeStudent(StudentId id) const;

    private:
        StudentRepository &m_students_repo;
        StudentAssessmentRepository &m_assessment_repo;
    };
}
