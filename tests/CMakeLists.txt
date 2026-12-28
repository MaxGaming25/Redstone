add_executable(redstone_tests core_tests.cpp)
target_link_libraries(redstone_tests PRIVATE redstone)
add_test(NAME redstone_tests COMMAND redstone_tests)
