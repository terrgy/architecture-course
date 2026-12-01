#include "enrollment_commands.hpp"

#include "cli_options.hpp"

#include <ostream>

namespace pos::infrastructure::cli {
    void EnrollmentCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "enrollment", "Manage student enrollments in rubrics");

        auto& add = *group.add_subcommand("add", "Enroll a student in a rubric");
        addIdOption(add, "--student", m_add_request.student_id, "Student ID");
        addIdOption(add, "--rubric", m_add_request.rubric_id, "Rubric ID");
        add.callback([this, &out] {
            m_add.execute(m_add_request);
            out << "Enrolled student " << m_add_request.student_id << " in rubric " << m_add_request.rubric_id << '\n';
        });

        auto& remove = *group.add_subcommand("remove", "Remove an enrollment without recorded evaluations");
        addIdOption(remove, "--student", m_remove_request.student_id, "Student ID");
        addIdOption(remove, "--rubric", m_remove_request.rubric_id, "Rubric ID");
        remove.callback([this, &out] {
            m_remove.execute(m_remove_request);
            out << "Unenrolled student " << m_remove_request.student_id
                << " from rubric " << m_remove_request.rubric_id << '\n';
        });
    }
}
