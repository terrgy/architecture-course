#pragma once

#include "storage_options.hpp"
#include "transaction.hpp"

#include <memory>

namespace pos::bootstrap {
    class ConfiguredTransactionFactory final : public application::TransactionFactory {
    public:
        explicit ConfiguredTransactionFactory(const infrastructure::cli::StorageOptions& options)
            : m_options(options) {}

        std::unique_ptr<application::Transaction> begin() override;

    private:
        const infrastructure::cli::StorageOptions& m_options;
        std::unique_ptr<application::TransactionFactory> m_selected;
    };
}
