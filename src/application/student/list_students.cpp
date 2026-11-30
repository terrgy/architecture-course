#include "list_students.hpp"

namespace pos::application::student {
    ListStudentsResult ListStudents::execute() {
        const auto transaction = m_transactions.begin();

        auto students = transaction->students().findAll();

        std::vector<StudentSummary> result;
        for (const auto& student : students) {
            result.emplace_back(student.getId().value, student.getName().getValue());
        }
        return ListStudentsResult{std::move(result)};
    }
}