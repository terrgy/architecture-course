foreach(backend IN ITEMS sqlite csv)
    add_test(NAME pos_cli_${backend}
        COMMAND bash "${CMAKE_CURRENT_SOURCE_DIR}/workflow.sh" "$<TARGET_FILE:pos>" "${backend}"
    )
    set_tests_properties(pos_cli_${backend} PROPERTIES LABELS cli)
endforeach()
