#include "console.hpp"

#include <CLI/CLI.hpp>
#include <exception>
#include <ostream>

namespace pos::infrastructure::cli {
    int Console::run(int argc, const char* const* argv, StorageOptions& storage,
                     std::ostream& out, std::ostream& err) {
        CLI::App root{"Evaluate students against a rubric", "pos"};
        root.require_subcommand(1);

        auto* database = root.add_option("--db", storage.database, "SQLite database file")->capture_default_str();
        auto* csv = root.add_option("--csv-dir", storage.csv_directory, "CSV snapshot directory");
        database->excludes(csv);

        m_students.registerWith(root, out);
        m_rubrics.registerWith(root, out);
        m_criteria.registerWith(root, out);
        m_enrollments.registerWith(root, out);
        m_evaluations.registerWith(root, out);
        m_totals.registerWith(root, out);

        try {
            root.parse(argc, argv);
            return 0;
        } catch (const CLI::ParseError& error) {
            return root.exit(error, out, err) == 0 ? 0 : 2;
        } catch (const std::exception& error) {
            err << "Error: " << error.what() << '\n';
            return 1;
        }
    }
}
