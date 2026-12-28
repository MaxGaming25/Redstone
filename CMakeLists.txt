cmake_minimum_required(VERSION 3.24)

project(MaxsRedstone
  VERSION 0.1.0
  LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(WIN32)
  add_executable(maxs_redstone WIN32
    src/winmain.cpp
    src/Core/Application.cpp
    src/Game/FpsVisualGame.cpp
    src/Platform/Windows/WindowWin32.cpp
  )
  target_link_libraries(maxs_redstone PRIVATE user32 gdi32)
else()
  add_executable(maxs_redstone
    src/main.cpp
    src/Core/Application.cpp
    src/Game/FpsVisualGame.cpp
  )
endif()

target_include_directories(maxs_redstone PRIVATE include)

if(MSVC)
  target_compile_options(maxs_redstone PRIVATE /W4 /permissive-)
else()
  target_compile_options(maxs_redstone PRIVATE -Wall -Wextra -Wpedantic)
endif()
