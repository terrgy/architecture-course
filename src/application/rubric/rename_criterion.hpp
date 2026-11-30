#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct RenameCriterionRequest {
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
        std::string new_name;
    };

    class RenameCriterion {
    public:
        explicit RenameCriterion(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RenameCriterionRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}