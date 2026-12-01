#pragma once

#include <sqlite3.h>

#include <filesystem>
#include <memory>
#include <string>
#include <string_view>

namespace pos::infrastructure::repo::sqlite {
    class Statement {
    public:
        Statement(sqlite3* database, const char* sql);
        ~Statement();

        Statement(const Statement&) = delete;
        Statement& operator=(const Statement&) = delete;

        void bindNull(int column);
        void bindText(int column, std::string_view value);
        void bindReal(int column, double value);
        bool next();
        void execute();
        void reset();
        bool isNull(int column) const;
        std::string text(int column) const;
        double real(int column) const;
        int integer(int column) const;

    private:
        sqlite3* m_database;
        sqlite3_stmt* m_statement = nullptr;
    };

    class Connection {
    public:
        explicit Connection(const std::filesystem::path& path);

        bool active() const noexcept;
        Statement prepare(const char* sql) const;
        void execute(const char* sql);
        int changes() const;
        void commit();

        // A repository can write several rows for one aggregate operation.
        // If that operation fails, none of its statements should be committed.
        template <typename Write>
        void writeAtomically(Write write) {
            execute("SAVEPOINT repository_write");
            try {
                write();
                execute("RELEASE repository_write");
            } catch (...) {
                if (active()) {
                    try {
                        execute("ROLLBACK TO repository_write");
                        execute("RELEASE repository_write");
                    } catch (...) {
                        // Closing the connection rolls back the outer transaction.
                        m_database.reset();
                    }
                }
                throw;
            }
        }

    private:
        struct CloseDatabase {
            void operator()(sqlite3* database) const noexcept;
        };

        void requireActive() const;
        std::unique_ptr<sqlite3, CloseDatabase> m_database;
    };
}
