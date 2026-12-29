find_package(Python COMPONENTS Interpreter REQUIRED)

add_executable(greet-app resources/greet.cpp)
add_executable(linger-app resources/linger.cpp)
add_executable(record-app resources/record.cpp)

add_executable(valgrind-heap-summary-test valgrind-heap-summary.cpp)
target_link_libraries(valgrind-heap-summary-test PRIVATE alloc_inspector_include)
add_test(NAME valgrind-heap-summary COMMAND valgrind-heap-summary-test)

add_executable(timed-process-test timed-process.cpp)
target_link_libraries(timed-process-test PRIVATE alloc_inspector_include)
add_test(NAME timed-process COMMAND timed-process-test)
set_tests_properties(timed-process PROPERTIES TIMEOUT 15)

file(GLOB TESTS "${CMAKE_CURRENT_SOURCE_DIR}/python/*-*.py")
foreach(TEST ${TESTS})
    get_filename_component(TEST_NAME ${TEST} NAME_WE)
    add_test(NAME ${TEST_NAME}
            COMMAND ${Python_EXECUTABLE} ${TEST}
            $<TARGET_FILE:alloc_inspector>
            $<TARGET_FILE:greet-app>
            $<TARGET_FILE:linger-app>
            $<TARGET_FILE:record-app>
            $<TARGET_FILE:stack_inspector_exec>)
endforeach()
