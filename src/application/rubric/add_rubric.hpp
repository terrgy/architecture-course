#pragma once

#include <cstdint>
#include <string>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct AddRubricRequest {
        std::string name;
        double max_total_score;
    };

    struct AddRubricResult {
        std::uint64_t rubric_id;
    };

    class AddRubric {
    public:
        explicit AddRubric(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] AddRubricResult execute(AddRubricRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}