#include "Core/FixedTimestep.h"
#include "Core/FrameStats.h"
#include "Core/Input.h"
#include "Engine/ECS.h"
#include "Math/Math.h"

#include <cstdio>

#define CHECK(x) do { if (!(x)) { std::printf("FAILED line %d: %s\n", __LINE__, #x); return 1; } } while (0)

int main() {
  Core::FixedTimestep time(0.01, 0.1);
  CHECK(time.Advance(0.005) == 0);
  CHECK(time.Advance(0.006) == 1);
  CHECK(time.Advance(5.0) <= 10);

  Core::FrameStats stats(1000);
  for (int i = 0; i < 990; ++i) stats.Add(0.01);
  for (int i = 0; i < 10; ++i) stats.Add(0.1);
  const auto result = stats.Compute();
  CHECK(result.frames == 1000 && result.low1 > 9.9 && result.low1 < 10.1);
  CHECK(result.average > 91.0 && result.average < 92.0);

  Core::InputState input;
  input.SetKey('W', true);
  CHECK(input.WasPressed('W') && input.IsDown('W'));
  input.EndStep();
  input.SetKey('W', true);
  CHECK(!input.WasPressed('W') && input.IsDown('W'));

  Engine::ECS ecs;
  const auto id = ecs.CreateEntity();
  CHECK(ecs.Set(id, 42) && *ecs.Get<int>(id) == 42);
  ecs.DestroyEntity(id);
  CHECK(ecs.EntityCount() == 0 && ecs.Get<int>(id) == nullptr);
  CHECK(!ecs.Set(id, 1));

  // A point straight ahead must land in the middle of the screen.
  const auto p = Math::Mat4::Translation(0, 0, 5) * Math::Mat4::Perspective(1.0f, 1.5f, 0.1f, 100.0f);
  CHECK(p.m[3][0] == 0.0f && p.m[3][1] == 0.0f && p.m[3][3] == 5.0f);
  CHECK(p.m[3][2] > 0.0f && p.m[3][2] < p.m[3][3]);

  std::printf("All tests passed\n");
  return 0;
}
