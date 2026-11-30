add_executable(pos_repository_tests
    application_workflow_test.cpp
    transaction_test.cpp
)
target_link_libraries(pos_repository_tests PRIVATE pos_repositories GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(pos_repository_tests NO_PRETTY_VALUES PROPERTIES LABELS repositories)
