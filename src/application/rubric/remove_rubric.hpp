#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct RemoveRubricRequest {
        std::uint64_t rubric_id;
    };

    class RemoveRubric {
    public:
        explicit RemoveRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RemoveRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}