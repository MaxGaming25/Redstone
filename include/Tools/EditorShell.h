#pragma once

namespace Tools {

class EditorShell {
public:
  void Initialize();
  void Tick(float dt);

private:
  bool open_ = false;
};

} // namespace Tools
