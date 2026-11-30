#pragma once

#include "total/list_totals_for_all_students_in_rubric.hpp"

#include <cstddef>
#include <filesystem>

namespace pos::infrastructure::exporting {
    class TotalsExport {
    public:
        explicit TotalsExport(application::total::ListTotalsForAllStudentsInRubric list_totals)
            : m_list_totals(list_totals) {}

        [[nodiscard]] std::size_t writeCsv(application::total::ListTotalsForAllStudentsInRubricRequest request,
                                           const std::filesystem::path& destination);

    private:
        application::total::ListTotalsForAllStudentsInRubric m_list_totals;
    };
}
