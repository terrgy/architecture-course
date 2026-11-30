#pragma once

#include "csv/csv_transaction_factory.hpp"
#include "sqlite/sqlite_transaction_factory.hpp"

#include <gtest/gtest.h>

#include <cerrno>
#include <cstdlib>
#include <filesystem>
#include <system_error>

namespace pos::infrastructure::repo::test {
    class TemporaryDirectory {
    public:
        TemporaryDirectory() {
            auto path = (std::filesystem::temp_directory_path() / "pos-repositories-XXXXXX").string();
            if (::mkdtemp(path.data()) == nullptr) {
                throw std::system_error(errno, std::generic_category(), "Cannot create test directory");
            }
            m_path = path;
        }

        ~TemporaryDirectory() {
            std::error_code ignored;
            std::filesystem::remove_all(m_path, ignored);
        }

        TemporaryDirectory(const TemporaryDirectory&) = delete;
        TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;

        const std::filesystem::path& path() const {
            return m_path;
        }

    private:
        std::filesystem::path m_path;
    };

    enum class Backend { Csv, Sqlite };

    inline std::string backendName(const testing::TestParamInfo<Backend>& info) {
        return info.param == Backend::Csv ? "Csv" : "Sqlite";
    }

    class RepositoryFixture : public testing::TestWithParam<Backend> {
    protected:
        std::unique_ptr<application::TransactionFactory> makeFactory() const {
            if (GetParam() == Backend::Csv) {
                return std::make_unique<CsvTransactionFactory>(m_directory.path() / "csv");
            }
            return std::make_unique<SqliteTransactionFactory>(m_directory.path() / "pos.sqlite");
        }

    private:
        TemporaryDirectory m_directory;
    };
}
