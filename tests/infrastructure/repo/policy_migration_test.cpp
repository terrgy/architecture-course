#include "repository_fixture.hpp"
#include "legacy_schema.hpp"
#include "sqlite/sqlite_connection.hpp"
#include "rubric/configure_rubric_calculation.hpp"
#include "total/get_total_for_student_in_rubric.hpp"
#include <fstream>

namespace pos::infrastructure::repo::test {
    namespace {
        void seedSqlite(const std::filesystem::path& path) {
            sqlite::Connection connection{path};
            connection.execute(legacy_schema);
            connection.execute(R"sql(
                INSERT INTO students VALUES ('00000000000000000001', 'Ada');
                INSERT INTO rubrics VALUES ('00000000000000000001', 'Course', 30, '00000000000000000002');
                INSERT INTO criteria VALUES ('00000000000000000001', '00000000000000000001', 'Homework', 10, 1);
                INSERT INTO criteria VALUES ('00000000000000000001', '00000000000000000002', 'Exam', 20, 3);
                INSERT INTO enrollments VALUES ('00000000000000000001', '00000000000000000001');
                INSERT INTO evaluations VALUES ('00000000000000000001', '00000000000000000001', '00000000000000000001', 8);
                UPDATE id_counters SET last_id = '00000000000000000001';
            )sql");
            connection.commit();
        }

        TEST(PolicyMigrationTest, SqliteV1ReadsPreserveTotalsAndMigrationPublishesOnlyOnCommit) {
            TemporaryDirectory directory;
            const auto path = directory.path() / "legacy.sqlite3";
            seedSqlite(path);
            SqliteTransactionFactory factory{path};
            EXPECT_EQ((application::total::GetTotalForStudentInRubric{factory}.execute({1, 1}).total.total_scores->total_score), 6);
            {
                sqlite::Connection connection{path};
                auto version = connection.prepare("PRAGMA user_version");
                ASSERT_TRUE(version.next());
                EXPECT_EQ(version.integer(0), 1); // Read scope rolled back its migration.
            }
            application::rubric::ConfigureRubricCalculation{factory}.execute({1,
                application::rubric::FractionSettings{"equal", {}}, std::nullopt});
            EXPECT_EQ((application::total::GetTotalForStudentInRubric{factory}.execute({1, 1}).total.total_scores->total_score), 12);
            {
                sqlite::Connection connection{path};
                auto version = connection.prepare("PRAGMA user_version");
                ASSERT_TRUE(version.next());
                EXPECT_EQ(version.integer(0), 2);
                auto check = connection.prepare("PRAGMA foreign_key_check");
                EXPECT_FALSE(check.next());
                auto weights = connection.prepare("SELECT COUNT(*) FROM criteria WHERE weight IS NOT NULL");
                ASSERT_TRUE(weights.next());
                EXPECT_EQ(weights.integer(0), 0);
            }
        }

        TEST(PolicyMigrationTest, FailedSqlitePolicyChangeLeavesVersionOneIntact) {
            TemporaryDirectory directory;
            const auto path = directory.path() / "legacy.sqlite3";
            seedSqlite(path);
            SqliteTransactionFactory factory{path};
            EXPECT_THROW((application::rubric::ConfigureRubricCalculation{factory}.execute({1,
                application::rubric::FractionSettings{"weighted", {{1, 1}}}, std::nullopt})), std::invalid_argument);
            sqlite::Connection connection{path};
            auto version = connection.prepare("PRAGMA user_version");
            ASSERT_TRUE(version.next());
            EXPECT_EQ(version.integer(0), 1);
            auto evaluation = connection.prepare("SELECT score FROM evaluations");
            ASSERT_TRUE(evaluation.next());
            EXPECT_EQ(evaluation.real(0), 8);
        }

        void write(const std::filesystem::path& directory, const char* file, const char* contents) {
            std::ofstream output{directory / file};
            output.exceptions(std::ios::failbit | std::ios::badbit);
            output << contents;
        }

        TEST(PolicyMigrationTest, LegacyCsvReadsAndPublishesPoliciesWithoutLosingEvaluationsOrCounters) {
            TemporaryDirectory directory;
            const auto snapshot = directory.path() / "snapshot-ABC123";
            std::filesystem::create_directory(snapshot);
            write(directory.path(), "CURRENT", "snapshot-ABC123\n");
            write(snapshot, "counters.csv", "last_student_id,last_rubric_id\n1,1\n");
            write(snapshot, "students.csv", "student_id,name\n1,Ada\n");
            write(snapshot, "rubrics.csv", "rubric_id,name,maximum,last_criterion_id\n1,Course,30,7\n");
            write(snapshot, "criteria.csv", "rubric_id,criterion_id,name,maximum,weight\n1,1,Homework,10,1\n1,2,Exam,20,3\n");
            write(snapshot, "enrollments.csv", "student_id,rubric_id\n1,1\n");
            write(snapshot, "evaluations.csv", "student_id,rubric_id,criterion_id,score\n1,1,1,8\n");
            CsvTransactionFactory factory{directory.path()};
            EXPECT_EQ((application::total::GetTotalForStudentInRubric{factory}.execute({1, 1}).total.total_scores->total_score), 6);
            application::rubric::ConfigureRubricCalculation{factory}.execute({1,
                application::rubric::FractionSettings{"equal", {}}, std::nullopt});
            EXPECT_EQ((application::total::GetTotalForStudentInRubric{factory}.execute({1, 1}).total.total_scores->total_score), 12);
            auto scope = factory.begin();
            EXPECT_EQ(scope->rubrics().nextCriterionId(domain::RubricId{1}).value, 8);
        }
    }
}
