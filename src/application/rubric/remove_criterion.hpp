#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct RemoveCriterionRequest {
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
    };

    class RemoveCriterion {
    public:
        explicit RemoveCriterion(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RemoveCriterionRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}