#pragma once

#include "total/list_totals_for_all_students_in_rubric.hpp"

#include <iosfwd>

namespace pos::infrastructure::exporting {
    void writeTotalsCsv(std::ostream& output, const application::total::ListTotalsForAllStudentsInRubricResult& report);
}
