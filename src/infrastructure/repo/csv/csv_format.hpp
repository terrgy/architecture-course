#pragma once

#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <string>
#include <string_view>
#include <vector>

namespace pos::infrastructure::repo::csv {
    using CsvRow = std::vector<std::string>;

    class CsvReader {
    public:
        CsvReader(const std::filesystem::path& path, std::initializer_list<std::string> header);
        bool read(CsvRow& row);

    private:
        bool readRecord(CsvRow& row);
        [[noreturn]] void malformed() const;

        std::filesystem::path m_path;
        std::ifstream m_input;
        std::size_t m_columns;
    };

    class CsvWriter {
    public:
        explicit CsvWriter(const std::filesystem::path& path);
        void write(std::initializer_list<std::string_view> row);
        void close();

    private:
        std::ofstream m_output;
    };
}
