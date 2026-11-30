#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::student {
    struct AddStudentRequest {
        std::string name;
    };

    struct AddStudentResult {
        std::uint64_t student_id;
    };

    class AddStudent {
    public:
        explicit AddStudent(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] AddStudentResult execute(AddStudentRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}