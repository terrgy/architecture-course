#include "totals_csv.hpp"

#include "../csv/write_row.hpp"
#include "../format_score.hpp"

#include <string>

namespace pos::infrastructure::exporting {
    void writeTotalsCsv(std::ostream& output, const application::total::ListTotalsForAllStudentsInRubricResult& report) {
        csv::writeRow(output, {"student_id", "student_name", "rubric_id", "rubric_name", "total_score", "max_total_score"});

        for (const auto& total : report.totals) {
            const auto score = total.total_scores ? formatScore(total.total_scores->total_score) : std::string{};
            const auto maximum = total.total_scores ? formatScore(total.total_scores->max_total_score) : std::string{};
            csv::writeRow(output, {std::to_string(total.student_id), total.student_name,
                                   std::to_string(total.rubric_id), total.rubric_name, score, maximum});
        }
    }
}
