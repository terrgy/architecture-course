#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::student {
    struct RenameStudentRequest {
        std::uint64_t student_id;
        std::string new_name;
    };

    class RenameStudent {
    public:
        explicit RenameStudent(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RenameStudentRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}