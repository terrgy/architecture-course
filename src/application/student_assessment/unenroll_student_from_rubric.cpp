#include "unenroll_student_from_rubric.hpp"

#include "../../domain/student_assessment/student_assessment_lifecycle_service.hpp"

namespace pos::application::student_assessment {
    void UnenrollStudentFromRubric::execute(UnenrollStudentFromRubricRequest request) {
        const auto transaction = m_transactions.begin();

        domain::StudentAssessmentLifecycleService service{
            transaction->assessments(), transaction->students(), transaction->rubrics()
        };
        service.unenrollStudentFromRubric(domain::StudentAssessmentId(
            domain::StudentId(request.student_id), domain::RubricId(request.rubric_id))
        );

        transaction->commit();
    }
}