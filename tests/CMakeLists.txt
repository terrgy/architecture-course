include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.18.0.tar.gz
    URL_HASH SHA256=6e3191c1455468b3fc35a417fb565c1c5071aee1b7e7f85e30cf48a98d37d8b5
)
set(INSTALL_GTEST OFF)
set(gtest_force_shared_crt ON)
FetchContent_MakeAvailable(googletest)

add_executable(pos_domain_tests
    domain/value_objects_test.cpp
    domain/student/student_test.cpp
    domain/student/student_lifecycle_service_test.cpp
    domain/rubric/rubric_test.cpp
    domain/rubric/criterion_changes_service_test.cpp
    domain/rubric/rubric_lifecycle_service_test.cpp
    domain/student_assessment/student_assessment_test.cpp
    domain/student_assessment/student_assessment_lifecycle_service_test.cpp
    domain/total/total_calculator_test.cpp
    domain/total/grading_scale_test.cpp
    domain/total/strategy_value_test.cpp
    domain/rubric/calculation_policy_test.cpp
)
target_include_directories(pos_domain_tests PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pos_domain_tests PRIVATE pos_domain GTest::gmock GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pos_domain_tests NO_PRETTY_VALUES PROPERTIES LABELS domain)

add_subdirectory(infrastructure/repo)
add_subdirectory(infrastructure/cli)
