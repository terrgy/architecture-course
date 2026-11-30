#include "enroll_student_in_rubric.hpp"

#include "../../domain/student_assessment/student_assessment_lifecycle_service.hpp"

namespace pos::application::student_assessment {
    void EnrollStudentInRubric::execute(EnrollStudentInRubricRequest request) {
        const auto transaction = m_transactions.begin();

        domain::StudentAssessmentLifecycleService service{
            transaction->assessments(), transaction->students(), transaction->rubrics()
        };
        service.enrollStudentInRubric(domain::StudentId(request.student_id), domain::RubricId(request.rubric_id));

        transaction->commit();
    }
}