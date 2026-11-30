#include "configured_transaction_factory.hpp"

#include "csv/csv_transaction_factory.hpp"
#include "sqlite/sqlite_transaction_factory.hpp"

namespace pos::bootstrap {
    std::unique_ptr<application::Transaction> ConfiguredTransactionFactory::begin() {
        using namespace infrastructure::repo;

        if (!m_selected) {
            // The console fills these options before the first handler begins a transaction.
            if (m_options.csv_directory) {
                m_selected = std::make_unique<CsvTransactionFactory>(*m_options.csv_directory);
            } else {
                m_selected = std::make_unique<SqliteTransactionFactory>(m_options.database);
            }
        }
        return m_selected->begin();
    }
}
