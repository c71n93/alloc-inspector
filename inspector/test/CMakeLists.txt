find_package(Python COMPONENTS Interpreter REQUIRED)

add_executable(greet-app resources/greet.cpp)
add_executable(linger-app resources/linger.cpp)

file(GLOB TESTS "${CMAKE_CURRENT_SOURCE_DIR}/python/*-*.py")
foreach(TEST ${TESTS})
    get_filename_component(TEST_NAME ${TEST} NAME_WE)
    add_test(NAME ${TEST_NAME}
            COMMAND ${Python_EXECUTABLE} ${TEST}
            $<TARGET_FILE:alloc_inspector>
            $<TARGET_FILE:greet-app>
            $<TARGET_FILE:linger-app>)
endforeach()
