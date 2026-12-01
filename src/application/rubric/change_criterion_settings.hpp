#pragma once

#include <cstdint>
#include <optional>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct ChangeCriterionSettingsRequest {
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
        double new_max_criterion_score;
        std::optional<double> new_weight;
    };

    class ChangeCriterionSettings {
    public:
        explicit ChangeCriterionSettings(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(ChangeCriterionSettingsRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}