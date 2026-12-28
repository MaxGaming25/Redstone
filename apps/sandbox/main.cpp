// Engine test program, not a game.
#include <windows.h>

#include "Redstone/Redstone.h"

namespace {

class Sandbox final : public Core::IGame {
public:
  void Update(float dt, const Core::InputState& in) override {
    previous_ = angle_;
    angle_ += dt;
    if (in.WasPressed(Core::Key::Escape)) quit_ = true;
    if (in.WasPressed(Core::Key::F3)) stress_ = !stress_;
  }
  void Render(Renderer::Renderer& renderer, float alpha) override {
    const float angle = previous_ + (angle_ - previous_) * alpha;
    Math::Mat4 model = Math::Mat4::RotationY(angle) * Math::Mat4::RotationX(angle * 0.6f);
    if (!stress_) {
      renderer.SetCamera(Math::Mat4::Translation(0.0f, 0.0f, 5.0f));
      renderer.DrawCube(model);
      return;
    }
    // Stress test: 22 x 22 x 22 = 10,648 cubes.
    renderer.SetCamera(Math::Mat4::Translation(0.0f, 0.0f, 120.0f));
    for (int x = 0; x < 22; ++x) {
      for (int y = 0; y < 22; ++y) {
        for (int z = 0; z < 22; ++z) {
          model.m[3][0] = (static_cast<float>(x) - 10.5f) * 4.0f;
          model.m[3][1] = (static_cast<float>(y) - 10.5f) * 4.0f;
          model.m[3][2] = (static_cast<float>(z) - 10.5f) * 4.0f;
          renderer.DrawCube(model);
        }
      }
    }
  }
  std::string Title() const override { return stress_ ? "Stress test (F3)" : "Redstone Sandbox (F3 stress)"; }
  bool ShouldQuit() const override { return quit_; }

private:
  float angle_ = 0.6f;
  float previous_ = 0.6f;
  bool quit_ = false;
  bool stress_ = false;
};

}  // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
  Sandbox sandbox;
  Core::AppConfig config;
  config.title = "Redstone Sandbox";
  config.texturePath = L"assets/red_brick_diff_4k.jpg";
  return Core::Application{}.Run(sandbox, config);
}
