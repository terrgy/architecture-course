add_executable(pos_repository_tests
    application_workflow_test.cpp
    transaction_test.cpp
    calculation_policy_test.cpp
    calculation_codec_test.cpp
    policy_migration_test.cpp
)
target_include_directories(pos_repository_tests PRIVATE "${PROJECT_SOURCE_DIR}/tests")
target_link_libraries(pos_repository_tests PRIVATE pos_repositories ${pos_sqlite_target} GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pos_repository_tests NO_PRETTY_VALUES PROPERTIES LABELS repositories)
