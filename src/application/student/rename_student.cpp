#include "rename_student.hpp"

namespace pos::application::student {
    void RenameStudent::execute(RenameStudentRequest request) {
        const domain::Name new_name(std::move(request.new_name));

        const auto transaction = m_transactions.begin();

        auto student = transaction->students().findById(domain::StudentId(request.student_id));
        if (!student) {
            throw std::domain_error("Student not found");
        }
        student->rename(new_name);
        transaction->students().update(*student);

        transaction->commit();
    }
}