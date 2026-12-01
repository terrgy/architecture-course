add_library(pos_domain STATIC
    total/fraction_strategy.cpp
    total/grading_scale.cpp
    rubric/criterion_changes_service.cpp
    rubric/rubric.cpp
    rubric/rubric_lifecycle_service.cpp
    student/student_lifecycle_service.cpp
    student_assessment/student_assessment.cpp
    student_assessment/student_assessment_lifecycle_service.cpp
)

target_compile_features(pos_domain PUBLIC cxx_std_20)
target_include_directories(pos_domain PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
