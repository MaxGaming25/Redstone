cmake_minimum_required(VERSION 3.24)

project(MaxsRedstone VERSION 0.3.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
  add_compile_options(/W4 /permissive-)
else()
  add_compile_options(-Wall -Wextra -Wpedantic)
endif()

enable_testing()
add_subdirectory(engine)
add_subdirectory(apps/sandbox)
add_subdirectory(tests)
