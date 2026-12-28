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
  }
  void Render(Renderer::Renderer& renderer, float alpha) override {
    const float angle = previous_ + (angle_ - previous_) * alpha;
    renderer.SetCamera(Math::Mat4::Translation(0.0f, 0.0f, 5.0f));
    renderer.DrawCube(Math::Mat4::RotationY(angle) * Math::Mat4::RotationX(angle * 0.6f));
  }
  std::string Title() const override { return "Redstone Sandbox"; }
  bool ShouldQuit() const override { return quit_; }

private:
  float angle_ = 0.6f;
  float previous_ = 0.6f;
  bool quit_ = false;
};

}  // namespace

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
  Sandbox sandbox;
  Core::AppConfig config;
  config.title = "Redstone Sandbox";
  config.texturePath = REDSTONE_ASSET_DIR L"/textures/brick/textures/red_brick_diff_4k.jpg";
  return Core::Application{}.Run(sandbox, config);
}
