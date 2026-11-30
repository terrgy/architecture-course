#pragma once

#include "student_assessment_repository.hpp"
#include "../rubric/rubric_repository.hpp"
#include "../student/student_repository.hpp"

namespace pos::domain {
    class StudentAssessmentLifecycleService {
    public:
        StudentAssessmentLifecycleService(StudentAssessmentRepository& assessment_repo, StudentRepository& student_repo, RubricRepository& rubric_repo)
            : m_assessment_repo(assessment_repo), m_student_repo(student_repo), m_rubric_repo(rubric_repo) {
        }

        StudentAssessmentId enrollStudentInRubric(StudentId student_id, RubricId rubric_id);
        void unenrollStudentFromRubric(StudentAssessmentId assessment_id);

    private:
        StudentAssessmentRepository& m_assessment_repo;
        StudentRepository& m_student_repo;
        RubricRepository& m_rubric_repo;
    };
}