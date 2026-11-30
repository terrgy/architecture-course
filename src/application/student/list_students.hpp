#pragma once

#include <cstdint>
#include <vector>
#include <string>

#include "../transaction.hpp"

namespace pos::application::student {
    struct StudentSummary {
        std::uint64_t student_id;
        std::string name;
    };

    struct ListStudentsResult {
        std::vector<StudentSummary> students;
    };

    class ListStudents {
    public:
        explicit ListStudents(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] ListStudentsResult execute();

    private:
        TransactionFactory& m_transactions;
    };
}