#pragma once

#include "transaction.hpp"

#include <filesystem>

namespace pos::infrastructure::repo {
    class CsvTransactionFactory final : public application::TransactionFactory {
    public:
        explicit CsvTransactionFactory(std::filesystem::path directory);
        std::unique_ptr<application::Transaction> begin() override;

    private:
        std::filesystem::path m_directory;
    };
}
