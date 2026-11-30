#pragma once

#include "transaction.hpp"

#include <filesystem>

namespace pos::infrastructure::repo {
    class SqliteTransactionFactory final : public application::TransactionFactory {
    public:
        explicit SqliteTransactionFactory(std::filesystem::path database);
        std::unique_ptr<application::Transaction> begin() override;

    private:
        std::filesystem::path m_database;
    };
}
