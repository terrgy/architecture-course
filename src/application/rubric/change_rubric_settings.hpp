#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::rubric {
    struct ChangeRubricSettingsRequest {
        std::uint64_t rubric_id;
        double new_max_score;
    };

    class ChangeRubricSettings {
    public:
        explicit ChangeRubricSettings(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(ChangeRubricSettingsRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}