#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Game {

struct VisualInput {
  bool moveForward = false;
  bool moveBack = false;
  bool strafeLeft = false;
  bool strafeRight = false;
  bool sprint = false;
  bool fire = false;
  bool reload = false;

  bool buySmg = false;
  bool buyRifle = false;
  bool buyShotgun = false;
  bool buySniper = false;
  int selectSlot = 0;
  bool qualityDown = false;
  bool qualityUp = false;

  bool toggleMenu = false;
  bool toggleShop = false;
  bool menuPrev = false;
  bool menuNext = false;
  bool menuApply = false;
  bool quitNow = false;

  float mouseDeltaX = 0.0f;
};

class FpsVisualGame {
public:
  void Initialize();
  void Resize(int width, int height);
  void Update(float dt, const VisualInput& input);
  void Render(std::uint32_t* pixels, int width, int height);
  [[nodiscard]] std::string HudText() const;
  [[nodiscard]] std::vector<std::string> OverlayLines() const;
  [[nodiscard]] bool ShouldQuit() const { return requestQuit_; }
  [[nodiscard]] bool IsUiOpen() const { return menuOpen_ || shopOpen_; }

private:
  struct WeaponDef {
    std::string name;
    int damage = 0;
    float fireRate = 1.0f;
    int magSize = 0;
    int maxReserve = 0;
    float reloadSeconds = 1.0f;
    float spread = 0.0f;
    int pellets = 1;
    int price = 0;
    float range = 18.0f;
  };

  struct WeaponState {
    WeaponDef def;
    int magAmmo = 0;
    int reserveAmmo = 0;
    float shootCd = 0.0f;
    float reloadCd = 0.0f;
  };

  struct Enemy {
    float x = 0.0f;
    float y = 0.0f;
    int hp = 100;
    bool alive = true;
  };

  struct Pickup {
    float x = 0.0f;
    float y = 0.0f;
    bool medkit = false;
  };

  enum class Quality { Low, Medium, High, Ultra };

  bool IsWall(float x, float y) const;
  float CastRay(float angle) const;
  void SpawnWave();
  void FireCurrentWeapon();
  void BuyWeapon(const std::string& name);
  void SelectSlot(int slot);
  int FindTarget(float aimAngle, float maxRange) const;
  void ApplyQuality(Quality q);
  int GetCurrentAmmo() const;
  int GetCurrentReserve() const;
  const WeaponDef* CurrentWeaponDef() const;
  void HandleMenus(const VisualInput& input);

private:
  std::vector<std::string> map_;
  int mapW_ = 0;
  int mapH_ = 0;

  float px_ = 1.5f;
  float py_ = 1.5f;
  float dir_ = 0.0f;
  int health_ = 100;
  int score_ = 0;
  int cash_ = 1000;
  int wave_ = 1;

  int renderW_ = 1280;
  int renderH_ = 720;
  Quality quality_ = Quality::High;
  int rayCount_ = 480;
  float maxViewDist_ = 25.0f;
  float enemySpeedScale_ = 1.0f;

  bool menuOpen_ = false;
  bool shopOpen_ = false;
  int menuIndex_ = 2;
  bool requestQuit_ = false;

  std::unordered_map<std::string, WeaponDef> weaponDefs_;
  std::unordered_map<std::string, WeaponState> weaponStates_;
  std::unordered_map<int, std::string> slots_;
  std::vector<std::string> owned_;
  int activeSlot_ = 1;

  std::vector<Enemy> enemies_;
  std::vector<Pickup> pickups_;
  std::vector<float> depth_;
};

} // namespace Game
