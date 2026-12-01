#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct AddCriterionRequest {
        std::uint64_t rubric_id;
        std::string name;
        double max_criterion_score;
        std::optional<double> weight;
    };

    struct AddCriterionResult {
        std::uint64_t criterion_id;
    };

    class AddCriterion {
    public:
        explicit AddCriterion(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] AddCriterionResult execute(AddCriterionRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}