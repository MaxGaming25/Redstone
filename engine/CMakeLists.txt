# The engine. It contains no game code.
add_library(redstone STATIC src/Engine/ECS.cpp)
target_include_directories(redstone PUBLIC include)

if(WIN32)
  target_sources(redstone PRIVATE
    src/Core/Application.cpp
    src/Platform/Windows/WindowWin32.cpp
    src/Renderer/Renderer.cpp)
  target_link_libraries(redstone PUBLIC user32 gdi32 d3d12 dxgi d3dcompiler windowscodecs ole32 dxguid)
endif()
