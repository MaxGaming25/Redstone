#pragma once

#include "Math/Math.h"

#include <memory>
#include <string>

namespace Renderer {

// DirectX 12 renderer. Direct3D types stay inside Renderer.cpp.
class Renderer {
public:
  Renderer();
  ~Renderer();
  Renderer(const Renderer&) = delete;
  Renderer& operator=(const Renderer&) = delete;

  // window is an HWND. texturePath may be any image Windows can read.
  bool Initialize(void* window, const std::wstring& texturePath);
  bool Resize(int width, int height);
  // Waits until the GPU queue has room. Call before reading input, for low latency.
  void WaitForFrame();
  void SetVSync(bool enabled);
  [[nodiscard]] bool VSync() const;
  bool BeginFrame();
  // The last camera set in a frame applies to every cube. Up to 100,000 cubes per frame.
  void SetCamera(const Math::Mat4& view, float fovY = 1.047f);
  void DrawCube(const Math::Mat4& model);
  bool EndFrame();

  [[nodiscard]] const std::string& GpuName() const;
  [[nodiscard]] const std::string& Error() const;
  // Warnings and errors from the DirectX debug layer (Debug builds only).
  [[nodiscard]] unsigned DebugMessageCount() const;

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};

}  // namespace Renderer
