#pragma once
#include <memory>

#include "../domain/student/student_repository.hpp"
#include "../domain/rubric/rubric_repository.hpp"
#include "../domain/student_assessment/student_assessment_repository.hpp"

namespace pos::application {
    class Transaction {
    public:
        // Discards uncommitted changes when the scope ends.
        virtual ~Transaction() = default;

        // All repositories share this transaction. Their references are valid
        // only while the transaction is active.
        virtual domain::StudentRepository &students() = 0;

        virtual domain::RubricRepository &rubrics() = 0;

        virtual domain::StudentAssessmentRepository &assessments() = 0;

        // Publishes all changes atomically and ends the scope on success.
        // A failed commit must leave no partial writes.
        virtual void commit() = 0;
    };

    class TransactionFactory {
    public:
        virtual ~TransactionFactory() = default;

        // Starts a new transaction. Returns a non-null scope or throws.
        virtual std::unique_ptr<Transaction> begin() = 0;
    };
}
