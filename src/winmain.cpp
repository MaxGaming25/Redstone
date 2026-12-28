#ifdef _WIN32
#include <windows.h>
#endif

#include "Core/Application.h"

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
  Core::Application app;
  return app.Run();
}
