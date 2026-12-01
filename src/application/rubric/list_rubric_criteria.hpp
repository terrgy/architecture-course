#pragma once

#include <cstdint>
#include <optional>
#include <vector>
#include <string>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct ListRubricCriteriaRequest {
        std::uint64_t rubric_id;
    };

    struct RubricCriterionSummary {
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
        std::string name;
        double max_criterion_score;
        std::optional<double> weight;
    };

    struct ListRubricCriteriaResult {
        std::vector<RubricCriterionSummary> criteria;
    };

    class ListRubricCriteria {
    public:
        explicit ListRubricCriteria(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] ListRubricCriteriaResult execute(ListRubricCriteriaRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}