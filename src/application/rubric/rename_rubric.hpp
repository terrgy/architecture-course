#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct RenameRubricRequest {
        std::uint64_t rubric_id;
        std::string new_name;
    };

    class RenameRubric {
    public:
        explicit RenameRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RenameRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}