find_package(SQLite3 3.24 QUIET)
if(TARGET SQLite3::SQLite3)
    set(pos_sqlite_target SQLite3::SQLite3)
elseif(TARGET SQLite::SQLite3)
    set(pos_sqlite_target SQLite::SQLite3)
else()
    include(FetchContent)
    FetchContent_Declare(
        pos_sqlite
        URL https://sqlite.org/2026/sqlite-amalgamation-3540100.zip
        URL_HASH SHA3_256=92281c86e2957f9b9305890f9ac04204caa7b677cc868dc326d942689df28e30
        DOWNLOAD_EXTRACT_TIMESTAMP FALSE
        TLS_VERIFY ON
    )
    FetchContent_MakeAvailable(pos_sqlite)

    find_package(Threads REQUIRED)
    add_library(pos_sqlite STATIC "${pos_sqlite_SOURCE_DIR}/sqlite3.c")
    target_include_directories(pos_sqlite SYSTEM PUBLIC "${pos_sqlite_SOURCE_DIR}")
    target_link_libraries(pos_sqlite PRIVATE Threads::Threads ${CMAKE_DL_LIBS} m)
    set(pos_sqlite_target pos_sqlite)
endif()

add_library(pos_repositories STATIC
    calculation_codec.cpp
    csv/csv_format.cpp
    csv/csv_snapshot.cpp
    csv/csv_transaction_factory.cpp
    sqlite/sqlite_connection.cpp
    sqlite/sqlite_student_repository.cpp
    sqlite/sqlite_rubric_repository.cpp
    sqlite/sqlite_assessment_repository.cpp
    sqlite/sqlite_transaction_factory.cpp
)
target_include_directories(pos_repositories PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pos_repositories PUBLIC pos_application PRIVATE ${pos_sqlite_target})

# Adapter integration tests also exercise migration through the native connection.
set(pos_sqlite_target "${pos_sqlite_target}" PARENT_SCOPE)
