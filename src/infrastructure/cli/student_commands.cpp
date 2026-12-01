#include "student_commands.hpp"

#include "cli_options.hpp"

#include <iomanip>
#include <ostream>

namespace pos::infrastructure::cli {
    void StudentCommands::registerWith(CLI::App& root, std::ostream& out) {
        auto& group = addGroup(root, "student", "Manage students");

        auto& add = *group.add_subcommand("add", "Add a student");
        add.add_option("--name", m_add_request.name, "Student name")->required();
        add.callback([this, &out] {
            const auto result = m_add.execute(m_add_request);
            out << "Added student " << result.student_id << '\n';
        });

        auto& list = *group.add_subcommand("list", "List students");
        list.callback([this, &out] {
            const auto result = m_list.execute();
            if (result.students.empty()) {
                out << "No students.\n";
            }
            for (const auto& student : result.students) {
                out << student.student_id << '\t' << std::quoted(student.name) << '\n';
            }
        });

        auto& rename = *group.add_subcommand("rename", "Rename a student");
        addIdOption(rename, "--student", m_rename_request.student_id, "Student ID");
        rename.add_option("--name", m_rename_request.new_name, "New student name")->required();
        rename.callback([this, &out] {
            m_rename.execute(m_rename_request);
            out << "Renamed student " << m_rename_request.student_id << '\n';
        });

        auto& remove = *group.add_subcommand("remove", "Remove a student without recorded evaluations");
        addIdOption(remove, "--student", m_remove_request.student_id, "Student ID");
        remove.callback([this, &out] {
            m_remove.execute(m_remove_request);
            out << "Removed student " << m_remove_request.student_id << '\n';
        });
    }
}
