#pragma once

#include "student/add_student.hpp"
#include "student/list_students.hpp"
#include "student/remove_student.hpp"
#include "student/rename_student.hpp"

#include <iosfwd>

namespace CLI { class App; }

namespace pos::infrastructure::cli {
    class StudentCommands {
    public:
        StudentCommands(application::student::AddStudent add,
                        application::student::ListStudents list,
                        application::student::RenameStudent rename,
                        application::student::RemoveStudent remove)
            : m_add(add), m_list(list), m_rename(rename), m_remove(remove) {}

        void registerWith(CLI::App& root, std::ostream& out);

    private:
        application::student::AddStudent m_add;
        application::student::ListStudents m_list;
        application::student::RenameStudent m_rename;
        application::student::RemoveStudent m_remove;
        application::student::AddStudentRequest m_add_request{};
        application::student::RenameStudentRequest m_rename_request{};
        application::student::RemoveStudentRequest m_remove_request{};
    };
}
