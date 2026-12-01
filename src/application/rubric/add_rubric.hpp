#pragma once

#include <cstdint>
#include <string>
#include "calculation_settings.hpp"

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct AddRubricRequest {
        std::string name;
        double max_total_score;
        std::string fraction_method = "weighted";
        std::string scale_method = "continuous";
        std::optional<double> minimum;
        std::optional<std::string> rounding;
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