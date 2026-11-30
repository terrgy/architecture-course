#include "remove_student.hpp"
#include "../../domain/student/student_lifecycle_service.hpp"
#include "../../domain/ids.hpp"

namespace pos::application::student {
    void RemoveStudent::execute(RemoveStudentRequest request) {
        const auto transaction = m_transactions.begin();

        domain::StudentLifecycleService service{
            transaction->students(), transaction->assessments()
        };
        service.removeStudent(domain::StudentId(request.student_id));

        transaction->commit();
    }
}