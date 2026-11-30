#pragma once

#include "total/get_total_for_student_in_rubric.hpp"
#include "total/list_totals_for_all_students_in_rubric.hpp"
#include "totals_export.hpp"

#include <iosfwd>
#include <string>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class TotalCommands {
    public:
        TotalCommands(application::total::GetTotalForStudentInRubric show,
                      application::total::ListTotalsForAllStudentsInRubric list,
                      exporting::TotalsExport export_totals)
            : m_show(show), m_list(list), m_export(export_totals) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::total::GetTotalForStudentInRubric m_show;
        application::total::ListTotalsForAllStudentsInRubric m_list;
        exporting::TotalsExport m_export;
        application::total::GetTotalForStudentInRubricRequest m_show_request{};
        application::total::ListTotalsForAllStudentsInRubricRequest m_list_request{};
        application::total::ListTotalsForAllStudentsInRubricRequest m_export_request{};
        std::string m_export_path;
    };
}
