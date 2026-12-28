if(WIN32)
  add_executable(redstone_sandbox WIN32 main.cpp)
  target_link_libraries(redstone_sandbox PRIVATE redstone)
  # Assets sit next to the .exe, so the build folder can be moved or shared.
  add_custom_command(TARGET redstone_sandbox POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:redstone_sandbox>/assets
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
      ${PROJECT_SOURCE_DIR}/assets/textures/brick/textures/red_brick_diff_4k.jpg
      $<TARGET_FILE_DIR:redstone_sandbox>/assets)
  set_target_properties(redstone_sandbox PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
endif()
