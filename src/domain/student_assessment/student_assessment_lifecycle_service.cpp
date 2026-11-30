#include "student_assessment_lifecycle_service.hpp"

namespace pos::domain {
    StudentAssessmentId StudentAssessmentLifecycleService::enrollStudentInRubric(StudentId student_id, RubricId rubric_id) {
        if (!m_student_repo.exists(student_id)) {
            throw std::domain_error("Student not found");
        }

        if (!m_rubric_repo.exists(rubric_id)) {
            throw std::domain_error("Rubric not found");
        }

        StudentAssessmentId id = {.student_id = student_id, .rubric_id = rubric_id};
        if (m_assessment_repo.exists(id)) {
            throw std::domain_error("Student is already enrolled in this rubric");
        }

        m_assessment_repo.add(StudentAssessment{id});
        return id;
    }

    void StudentAssessmentLifecycleService::unenrollStudentFromRubric(StudentAssessmentId id) {
        if (!m_student_repo.exists(id.student_id)) {
            throw std::domain_error("Student not found");
        }

        if (!m_rubric_repo.exists(id.rubric_id)) {
            throw std::domain_error("Rubric not found");
        }

        if (!m_assessment_repo.exists(id)) {
            throw std::domain_error("Student is not enrolled in this rubric");
        }

        if (m_assessment_repo.hasEvaluationsFor(id)) {
            throw std::domain_error("Cannot unenroll student from rubric with recorded evaluations");
        }

        m_assessment_repo.remove(id);
    }
}
