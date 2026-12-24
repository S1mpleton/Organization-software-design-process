add_executable(unit_tests tests.cpp)
target_link_libraries(unit_tests PRIVATE commands)
add_test(NAME command_tests COMMAND unit_tests)
