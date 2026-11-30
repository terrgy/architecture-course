#include "csv_format.hpp"

#include <stdexcept>
#include <utility>

namespace pos::infrastructure::repo::csv {
    CsvReader::CsvReader(const std::filesystem::path& path, std::initializer_list<std::string> header)
        : m_path(path), m_input(path, std::ios::binary), m_columns(header.size()) {
        if (!m_input.is_open()) {
            throw std::runtime_error("Cannot open CSV file " + path.string());
        }
        m_input.exceptions(std::ios::badbit);
        CsvRow actual;
        if (!read(actual) || actual != CsvRow(header)) {
            malformed();
        }
    }

    bool CsvReader::read(CsvRow& row) {
        if (!readRecord(row)) {
            return false;
        }
        if (row.size() != m_columns) {
            malformed();
        }
        return true;
    }

    bool CsvReader::readRecord(CsvRow& row) {
        row.clear();
        if (m_input.peek() == std::char_traits<char>::eof()) {
            return false;
        }

        // A quoted field can span physical lines and uses two quotes for one quote.
        for (;;) {
            std::string field;
            if (m_input.peek() == '"') {
                m_input.get();
                for (;;) {
                    const auto character = m_input.get();
                    if (character == std::char_traits<char>::eof()) {
                        malformed();
                    }
                    if (character == '"') {
                        if (m_input.peek() != '"') {
                            break;
                        }
                        m_input.get();
                    }
                    field.push_back(static_cast<char>(character));
                }
            } else {
                auto character = m_input.peek();
                while (character != ',' && character != '\r' && character != '\n'
                       && character != std::char_traits<char>::eof()) {
                    if (character == '"') {
                        malformed();
                    }
                    field.push_back(static_cast<char>(m_input.get()));
                    character = m_input.peek();
                }
            }

            row.push_back(std::move(field));
            const auto separator = m_input.get();
            switch (separator) {
                case ',':
                    break;
                case '\r':
                    if (m_input.get() != '\n') {
                        malformed();
                    }
                    return true;
                case '\n':
                case std::char_traits<char>::eof():
                    return true;
                default:
                    malformed();
            }
        }
    }

    void CsvReader::malformed() const {
        throw std::runtime_error("Malformed CSV file " + m_path.string());
    }

    CsvWriter::CsvWriter(const std::filesystem::path& path) {
        m_output.exceptions(std::ios::failbit | std::ios::badbit);
        m_output.open(path, std::ios::binary);
    }

    void CsvWriter::write(std::initializer_list<std::string_view> row) {
        bool first = true;
        for (const auto field : row) {
            if (!first) {
                m_output.put(',');
            }
            first = false;
            if (field.find_first_of(",\"\r\n") == std::string_view::npos) {
                m_output << field;
                continue;
            }
            m_output.put('"');
            for (const auto character : field) {
                if (character == '"') {
                    m_output.put('"');
                }
                m_output.put(character);
            }
            m_output.put('"');
        }
        m_output << "\r\n";
    }

    void CsvWriter::close() {
        m_output.close();
    }
}
