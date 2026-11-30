#pragma once

#include "student_assessment/enroll_student_in_rubric.hpp"
#include "student_assessment/unenroll_student_from_rubric.hpp"

#include <iosfwd>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class EnrollmentCommands {
    public:
        EnrollmentCommands(application::student_assessment::EnrollStudentInRubric add,
                            application::student_assessment::UnenrollStudentFromRubric remove)
            : m_add(add), m_remove(remove) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::student_assessment::EnrollStudentInRubric m_add;
        application::student_assessment::UnenrollStudentFromRubric m_remove;
        application::student_assessment::EnrollStudentInRubricRequest m_add_request{};
        application::student_assessment::UnenrollStudentFromRubricRequest m_remove_request{};
    };
}
