cmake_minimum_required(VERSION 4.3)
project(pos)

set(CMAKE_CXX_STANDARD 20)


add_executable(pos src/main.cpp
        src/domain/ids.hpp
        src/domain/student/student.hpp
        src/domain/rubric/rubric.hpp
        src/domain/student_assessment/student_assessment.hpp
        src/domain/student_assessment/student_assessment.cpp
        src/domain/rubric/rubric.cpp
        src/domain/name.hpp
        src/domain/scores.hpp
        src/domain/rubric/criterion.hpp
        src/domain/rubric/criterion_weight.hpp
        src/domain/rubric/criterion_changes_service.hpp
        src/domain/rubric/criterion_changes_service.cpp
        src/domain/student_assessment/student_assessment_repository.hpp
        src/domain/student/student_repository.hpp
        src/domain/student/student_lifecycle_service.hpp
        src/domain/student/student_lifecycle_service.cpp
        src/domain/rubric/rubric_lifecycle_service.hpp
        src/domain/rubric/rubric_lifecycle_service.cpp
        src/domain/rubric/rubric_repository.hpp
        src/domain/student_assessment/student_assessment_lifecycle_service.hpp
        src/domain/student_assessment/student_assessment_lifecycle_service.cpp
        src/application/transaction.hpp
        src/application/student/add_student.hpp
        src/application/student/add_student.cpp
        src/application/student/remove_student.hpp
        src/application/student/remove_student.cpp
        src/application/student/rename_student.hpp
        src/application/student/rename_student.cpp
        src/application/student/list_students.hpp
        src/application/student/list_students.cpp
)