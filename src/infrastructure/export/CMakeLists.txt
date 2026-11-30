add_library(pos_export STATIC
    totals_csv.cpp
    totals_export.cpp
)
target_include_directories(pos_export PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}")
target_link_libraries(pos_export PUBLIC pos_application)
