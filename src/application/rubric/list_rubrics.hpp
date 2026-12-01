#pragma once

#include <cstdint>
#include <vector>
#include <string>
#include "calculation_settings.hpp"

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct RubricSummary {
        std::uint64_t rubric_id;
        std::string name;
        double max_total_score;
        FractionSettings fraction;
        ScaleSettings scale;
    };

    struct ListRubricsResult {
        std::vector<RubricSummary> rubrics;
    };

    class ListRubrics {
    public:
        explicit ListRubrics(TransactionFactory& transactions) : m_transactions(transactions) {}
        [[nodiscard]] ListRubricsResult execute();

    private:
        TransactionFactory& m_transactions;
    };
}