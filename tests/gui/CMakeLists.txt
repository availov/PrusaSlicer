add_executable(gui_tests gui_tests.cpp)
target_link_libraries(gui_tests PRIVATE Catch2::Catch2 TBB::tbb TBB::tbbmalloc libslic3r_gui)
set_property(TARGET gui_tests PROPERTY FOLDER "tests")

get_directory_property(wx_includes DIRECTORY "${PROJECT_SOURCE_DIR}/src"
                       DEFINITION wxWidgets_INCLUDE_DIRS)
get_directory_property(wx_defines DIRECTORY "${PROJECT_SOURCE_DIR}/src"
                       DEFINITION wxWidgets_DEFINITIONS)
target_include_directories(gui_tests SYSTEM PRIVATE ${wx_includes})
target_compile_definitions(gui_tests PRIVATE ${wx_defines}
                           TEST_RESOURCES_DIR="${SLIC3R_RESOURCES_DIR}")

find_program(XVFB_RUN xvfb-run)
if (XVFB_RUN)
    add_test(NAME gui_tests COMMAND "${XVFB_RUN}" -a $<TARGET_FILE:gui_tests> ${CATCH_EXTRA_ARGS})
else()
    add_test(NAME gui_tests COMMAND gui_tests ${CATCH_EXTRA_ARGS})
    set_tests_properties(gui_tests PROPERTIES SKIP_RETURN_CODE 77)
endif()
set_tests_properties(gui_tests PROPERTIES TIMEOUT 30)
