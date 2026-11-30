#include "total_commands.hpp"

#include "../format_score.hpp"
#include "cli_options.hpp"

#include <iomanip>
#include <ostream>

namespace pos::infrastructure::cli {
    namespace {
        void printTotal(std::ostream& out, const application::total::TotalSummary& total) {
            out << total.student_id << '\t' << std::quoted(total.student_name)
                << '\t' << std::quoted(total.rubric_name) << '\t';
            if (total.total_scores) {
                out << formatScore(total.total_scores->total_score) << " / "
                    << formatScore(total.total_scores->max_total_score) << '\n';
            } else {
                out << "Unavailable (no criteria)\n";
            }
        }
    }

    void TotalCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "total", "Calculate or export totals");

        auto& show = *group.add_subcommand("show", "Show one student's total in a rubric");
        addIdOption(show, "--student", m_show_request.student_id, "Student ID");
        addIdOption(show, "--rubric", m_show_request.rubric_id, "Rubric ID");
        show.callback([this, &out] {
            printTotal(out, m_show.execute(m_show_request).total);
        });

        auto& list = *group.add_subcommand("list", "Show totals for all enrolled students in a rubric");
        addIdOption(list, "--rubric", m_list_request.rubric_id, "Rubric ID");
        list.callback([this, &out] {
            const auto result = m_list.execute(m_list_request);
            if (result.totals.empty()) {
                out << "No enrolled students.\n";
            }
            for (const auto& total : result.totals) {
                printTotal(out, total);
            }
        });

        auto& csv = *group.add_subcommand("export", "Export a rubric's totals to a new CSV file");
        addIdOption(csv, "--rubric", m_export_request.rubric_id, "Rubric ID");
        csv.add_option("--output", m_export_path, "New CSV file path")->required();
        csv.callback([this, &out] {
            const auto row_count = m_export.writeCsv(m_export_request, m_export_path);
            out << "Exported " << row_count << " student totals to " << std::quoted(m_export_path) << '\n';
        });
    }
}
