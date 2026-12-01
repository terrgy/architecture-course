add_library(pos_application STATIC
    student/add_student.cpp
    student/list_students.cpp
    student/remove_student.cpp
    student/rename_student.cpp

    rubric/calculation_settings.cpp
    rubric/criterion_calculation.cpp
    rubric/configure_rubric_calculation.cpp
    rubric/add_rubric.cpp
    rubric/change_rubric_settings.cpp
    rubric/list_rubrics.cpp
    rubric/remove_rubric.cpp
    rubric/rename_rubric.cpp

    rubric/add_criterion.cpp
    rubric/change_criterion_settings.cpp
    rubric/list_rubric_criteria.cpp
    rubric/remove_criterion.cpp
    rubric/rename_criterion.cpp

    student_assessment/cancel_evaluation.cpp
    student_assessment/correct_evaluation.cpp
    student_assessment/enroll_student_in_rubric.cpp
    student_assessment/list_student_evaluations_in_rubric.cpp
    student_assessment/record_evaluation.cpp
    student_assessment/unenroll_student_from_rubric.cpp

    total/get_total_for_student_in_rubric.cpp
    total/list_totals_for_all_students_in_rubric.cpp
)

target_include_directories(pos_application PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pos_application PUBLIC pos_domain)
