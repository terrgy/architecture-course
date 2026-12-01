#include "sqlite_connection.hpp"

#include <stdexcept>

namespace pos::infrastructure::repo::sqlite {
    namespace {
        [[noreturn]] void fail(sqlite3* database, int result, const char* operation) {
            const auto* message = database ? sqlite3_errmsg(database) : sqlite3_errstr(result);
            throw std::runtime_error(std::string(operation) + " (SQLite " + std::to_string(result) + "): " + message);
        }

        void check(sqlite3* database, int result, const char* operation) {
            if (result != SQLITE_OK) {
                fail(database, result, operation);
            }
        }

        void run(sqlite3* database, const char* sql) {
            check(database, sqlite3_exec(database, sql, nullptr, nullptr, nullptr), sql);
        }
    }

    Statement::Statement(sqlite3* database, const char* sql) : m_database(database) {
        check(m_database, sqlite3_prepare_v2(m_database, sql, -1, &m_statement, nullptr), "Prepare statement");
    }

    Statement::~Statement() {
        sqlite3_finalize(m_statement);
    }

    void Statement::bindNull(int column) {
        check(m_database, sqlite3_bind_null(m_statement, column), "Bind null");
    }

    void Statement::bindText(int column, std::string_view value) {
        check(m_database, sqlite3_bind_text64(m_statement, column, value.data(), value.size(),
            SQLITE_TRANSIENT, SQLITE_UTF8), "Bind text");
    }

    void Statement::bindReal(int column, double value) {
        check(m_database, sqlite3_bind_double(m_statement, column, value), "Bind score");
    }

    bool Statement::next() {
        const auto result = sqlite3_step(m_statement);
        switch (result) {
            case SQLITE_ROW:
                return true;
            case SQLITE_DONE:
                return false;
            default:
                fail(m_database, result, "Run prepared statement");
        }
    }

    void Statement::execute() {
        if (next()) {
            throw std::logic_error("SQLite write unexpectedly returned a row");
        }
    }

    void Statement::reset() {
        check(m_database, sqlite3_reset(m_statement), "Reset statement");
    }

    bool Statement::isNull(int column) const {
        return sqlite3_column_type(m_statement, column) == SQLITE_NULL;
    }

    std::string Statement::text(int column) const {
        const auto* value = sqlite3_column_text(m_statement, column);
        if (!value) {
            throw std::runtime_error("Cannot read text column from SQLite");
        }
        return {reinterpret_cast<const char*>(value), static_cast<std::size_t>(sqlite3_column_bytes(m_statement, column))};
    }

    double Statement::real(int column) const {
        const auto type = sqlite3_column_type(m_statement, column);
        if (type != SQLITE_FLOAT && type != SQLITE_INTEGER) {
            throw std::runtime_error("Invalid numeric column in SQLite");
        }
        return sqlite3_column_double(m_statement, column);
    }

    int Statement::integer(int column) const {
        return sqlite3_column_int(m_statement, column);
    }

    Connection::Connection(const std::filesystem::path& path) {
        sqlite3* database = nullptr;
        const auto result = sqlite3_open_v2(path.c_str(), &database, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE, nullptr);
        m_database.reset(database);
        check(database, result, "Open SQLite store");
        check(database, sqlite3_busy_timeout(database, 5000), "Set SQLite busy timeout");
        run(database, "PRAGMA foreign_keys = ON");
        run(database, "BEGIN IMMEDIATE");
    }

    void Connection::CloseDatabase::operator()(sqlite3* database) const noexcept {
        sqlite3_close_v2(database);
    }

    bool Connection::active() const noexcept {
        return m_database && !sqlite3_get_autocommit(m_database.get());
    }

    void Connection::requireActive() const {
        if (!active()) {
            throw std::logic_error("SQLite transaction has ended");
        }
    }

    Statement Connection::prepare(const char* sql) const {
        requireActive();
        return {m_database.get(), sql};
    }

    void Connection::execute(const char* sql) {
        requireActive();
        run(m_database.get(), sql);
    }

    int Connection::changes() const {
        requireActive();
        return sqlite3_changes(m_database.get());
    }

    void Connection::commit() {
        execute("COMMIT");
        m_database.reset();
    }
}
