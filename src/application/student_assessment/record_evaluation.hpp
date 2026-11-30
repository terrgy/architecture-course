#pragma once

#include <cstdint>

#include "../transaction.hpp"

namespace pos::application::student_assessment {
    struct RecordEvaluationRequest {
        std::uint64_t student_id;
        std::uint64_t rubric_id;
        std::uint64_t criterion_id;
        double score;
    };

    class RecordEvaluation {
    public:
        explicit RecordEvaluation(TransactionFactory& transactions) : m_transactions(transactions) {}
        void execute(RecordEvaluationRequest request);

    private:
        TransactionFactory& m_transactions;
    };
}