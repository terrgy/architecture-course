#include "add_student.hpp"

namespace pos::application::student {
    AddStudentResult AddStudent::execute(AddStudentRequest request) {
        const domain::Name name(std::move(request.name));

        const auto transaction = m_transactions.begin();

        const auto id = transaction->students().nextId();
        transaction->students().add(domain::Student(id, name));

        transaction->commit();
        return AddStudentResult{.student_id = id.value};
    }
}