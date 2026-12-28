#pragma once

#include <string>
#include <unordered_map>
#include <vector>

namespace Game {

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
  float shootCooldown = 0.0f;
  float reloadTimer = 0.0f;
};

struct Enemy {
  float x = 0.0f;
  float y = 0.0f;
  int hp = 0;
  int maxHp = 0;
  float speed = 0.0f;
  float attackCooldown = 0.0f;
  bool alive = true;
};

class FpsGame {
public:
  void Initialize();
  void Update(float dt);
  void HandleCommand(char key);
  void AddLook(float yawDelta);

  [[nodiscard]] bool ShouldQuit() const { return quit_; }
  [[nodiscard]] std::string HudLine() const;

private:
  void ResetRun();
  void SpawnWave();
  void MovePlayer(float dt);
  void UpdateEnemies(float dt);
  void Fire();
  void Reload();
  void BuyWeapon(const std::string& name);
  void SelectSlot(int slot);
  void AwardKill(Enemy& enemy);
  int FindTargetIndex() const;
  bool IsWall(float x, float y) const;
  bool CanMove(float x, float y) const;

private:
  struct Player {
    float x = 1.5f;
    float y = 1.5f;
    float dir = 0.0f;
    int health = 100;
    int score = 0;
    int cash = 1000;
    int activeSlot = 1;
  } player_;

  std::vector<std::string> map_;
  int mapW_ = 0;
  int mapH_ = 0;

  std::unordered_map<std::string, WeaponDef> weaponDefs_;
  std::unordered_map<std::string, WeaponState> weaponStates_;
  std::unordered_map<int, std::string> slots_;
  std::vector<std::string> owned_;

  std::vector<Enemy> enemies_;

  int wave_ = 1;
  bool quit_ = false;

  int moveForward_ = 0;
  int moveStrafe_ = 0;
  bool sprint_ = false;
};

} // namespace Game
