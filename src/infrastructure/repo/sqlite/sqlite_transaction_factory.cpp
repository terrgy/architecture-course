#include "sqlite_transaction_factory.hpp"

#include "sqlite_assessment_repository.hpp"
#include "sqlite_connection.hpp"
#include "sqlite_rubric_repository.hpp"
#include "sqlite_student_repository.hpp"

#include <stdexcept>

namespace pos::infrastructure::repo {
    namespace {
        using namespace sqlite;

        constexpr auto schema = R"sql(
            CREATE TABLE id_counters (
                kind TEXT PRIMARY KEY NOT NULL,
                last_id TEXT NOT NULL
            );
            INSERT INTO id_counters (kind, last_id) VALUES
                ('student', '00000000000000000000'), ('rubric', '00000000000000000000');

            CREATE TABLE students (
                id TEXT PRIMARY KEY NOT NULL,
                name TEXT NOT NULL
            );
            CREATE TABLE rubrics (
                id TEXT PRIMARY KEY NOT NULL,
                name TEXT NOT NULL,
                maximum REAL NOT NULL,
                last_criterion_id TEXT NOT NULL,
                fraction_method TEXT NOT NULL DEFAULT 'weighted',
                scale_method TEXT NOT NULL DEFAULT 'continuous',
                minimum REAL,
                rounding TEXT
            );
            CREATE TABLE criteria (
                rubric_id TEXT NOT NULL REFERENCES rubrics(id) ON DELETE CASCADE,
                id TEXT NOT NULL,
                name TEXT NOT NULL,
                maximum REAL NOT NULL,
                weight REAL,
                PRIMARY KEY (rubric_id, id)
            );
            CREATE TABLE enrollments (
                student_id TEXT NOT NULL REFERENCES students(id),
                rubric_id TEXT NOT NULL REFERENCES rubrics(id),
                PRIMARY KEY (student_id, rubric_id)
            );
            CREATE TABLE evaluations (
                student_id TEXT NOT NULL,
                rubric_id TEXT NOT NULL,
                criterion_id TEXT NOT NULL,
                score REAL NOT NULL,
                PRIMARY KEY (student_id, rubric_id, criterion_id),
                FOREIGN KEY (student_id, rubric_id) REFERENCES enrollments(student_id, rubric_id),
                FOREIGN KEY (rubric_id, criterion_id) REFERENCES criteria(rubric_id, id)
            );
            CREATE INDEX enrollments_by_rubric ON enrollments(rubric_id, student_id);
            CREATE INDEX evaluations_by_criterion ON evaluations(rubric_id, criterion_id);

            PRAGMA application_id = 0x504f5300;
            PRAGMA user_version = 2;
        )sql";

        // Connection has already begun a transaction. Rebuild the dependent tables
        // together so a failed migration leaves the complete version-1 store intact.
        constexpr auto migrate_v1 = R"sql(
            ALTER TABLE rubrics ADD COLUMN fraction_method TEXT NOT NULL DEFAULT 'weighted';
            ALTER TABLE rubrics ADD COLUMN scale_method TEXT NOT NULL DEFAULT 'continuous';
            ALTER TABLE rubrics ADD COLUMN minimum REAL;
            ALTER TABLE rubrics ADD COLUMN rounding TEXT;
            CREATE TEMP TABLE saved_evaluations AS SELECT * FROM evaluations;
            DROP TABLE evaluations;
            CREATE TABLE criteria_v2 (
                rubric_id TEXT NOT NULL REFERENCES rubrics(id) ON DELETE CASCADE,
                id TEXT NOT NULL,
                name TEXT NOT NULL,
                maximum REAL NOT NULL,
                weight REAL,
                PRIMARY KEY (rubric_id, id)
            );
            INSERT INTO criteria_v2 SELECT * FROM criteria;
            DROP TABLE criteria;
            ALTER TABLE criteria_v2 RENAME TO criteria;
            CREATE TABLE evaluations (
                student_id TEXT NOT NULL,
                rubric_id TEXT NOT NULL,
                criterion_id TEXT NOT NULL,
                score REAL NOT NULL,
                PRIMARY KEY (student_id, rubric_id, criterion_id),
                FOREIGN KEY (student_id, rubric_id) REFERENCES enrollments(student_id, rubric_id),
                FOREIGN KEY (rubric_id, criterion_id) REFERENCES criteria(rubric_id, id)
            );
            INSERT INTO evaluations SELECT * FROM saved_evaluations;
            DROP TABLE saved_evaluations;
            CREATE INDEX evaluations_by_criterion ON evaluations(rubric_id, criterion_id);
            PRAGMA user_version = 2;
        )sql";

        int readPragma(const Connection& connection, const char* pragma) {
            auto query = connection.prepare(pragma);
            if (!query.next()) {
                throw std::runtime_error("Missing SQLite store metadata");
            }
            return query.integer(0);
        }

        void initializeSchema(Connection& connection) {
            if (readPragma(connection, "PRAGMA foreign_keys") != 1) {
                throw std::runtime_error("SQLite store requires foreign key enforcement");
            }
            const auto application_id = readPragma(connection, "PRAGMA application_id");
            const auto version = readPragma(connection, "PRAGMA user_version");
            if (application_id == 0 && version == 0) {
                connection.execute(schema);
            } else if (application_id == 0x504f5300 && version == 1) {
                connection.execute(migrate_v1);
            } else if (application_id != 0x504f5300 || version != 2) {
                throw std::runtime_error("Unsupported SQLite store format");
            }
        }

        class SqliteTransaction final : public application::Transaction {
        public:
            explicit SqliteTransaction(const std::filesystem::path& database)
                : m_connection(database), m_students(m_connection), m_rubrics(m_connection),
                  m_assessments(m_connection, m_rubrics) {
                initializeSchema(m_connection);
            }

            domain::StudentRepository& students() override {
                requireActive();
                return m_students;
            }

            domain::RubricRepository& rubrics() override {
                requireActive();
                return m_rubrics;
            }

            domain::StudentAssessmentRepository& assessments() override {
                requireActive();
                return m_assessments;
            }

            void commit() override {
                m_connection.commit();
            }

        private:
            void requireActive() const {
                if (!m_connection.active()) {
                    throw std::logic_error("SQLite transaction has ended");
                }
            }

            Connection m_connection;
            SqliteStudentRepository m_students;
            SqliteRubricRepository m_rubrics;
            SqliteAssessmentRepository m_assessments;
        };
    }

    SqliteTransactionFactory::SqliteTransactionFactory(std::filesystem::path database)
        : m_database(std::filesystem::absolute(database)) {}

    std::unique_ptr<application::Transaction> SqliteTransactionFactory::begin() {
        return std::make_unique<SqliteTransaction>(m_database);
    }
}
