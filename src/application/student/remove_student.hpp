#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student {
    struct RemoveStudentRequest {
        std::uint64_t student_id;
    };

    class RemoveStudent {
    public:
        explicit RemoveStudent(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RemoveStudentRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}