#pragma once

#include "criterion_commands.hpp"
#include "enrollment_commands.hpp"
#include "grade_commands.hpp"
#include "rubric_commands.hpp"
#include "storage_options.hpp"
#include "student_commands.hpp"
#include "total_commands.hpp"

#include <iosfwd>
#include <utility>

namespace pos::infrastructure::cli {
    class Console {
    public:
        Console(StudentCommands students, RubricCommands rubrics, CriterionCommands criteria,
                EnrollmentCommands enrollments, GradeCommands grades, TotalCommands totals)
            : m_students(std::move(students)), m_rubrics(std::move(rubrics)), m_criteria(std::move(criteria)),
              m_enrollments(std::move(enrollments)), m_grades(std::move(grades)), m_totals(std::move(totals)) {}

        int run(int argc, const char* const* argv, StorageOptions& storage,
                std::ostream& out, std::ostream& err);

    private:
        StudentCommands m_students;
        RubricCommands m_rubrics;
        CriterionCommands m_criteria;
        EnrollmentCommands m_enrollments;
        GradeCommands m_grades;
        TotalCommands m_totals;
    };
}
