#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct CancelEvaluationRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
    };

    class CancelEvaluation {
    public:
        explicit CancelEvaluation(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(CancelEvaluationRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}