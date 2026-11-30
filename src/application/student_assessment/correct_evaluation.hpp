#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct CorrectEvaluationRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
        double score;
    };

    class CorrectEvaluation {
    public:
        explicit CorrectEvaluation(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(CorrectEvaluationRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}