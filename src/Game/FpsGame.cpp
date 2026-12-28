#include "Game/FpsGame.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>

namespace {
constexpr float kPi = 3.1415926535f;

float WrapAngle(float v) {
  while (v > kPi) v -= kPi * 2.0f;
  while (v < -kPi) v += kPi * 2.0f;
  return v;
}

float Dist(float x1, float y1, float x2, float y2) {
  const float dx = x1 - x2;
  const float dy = y1 - y2;
  return std::sqrt(dx * dx + dy * dy);
}

bool Has(const std::vector<std::string>& v, const std::string& k) {
  return std::find(v.begin(), v.end(), k) != v.end();
}

} // namespace

namespace Game {

void FpsGame::Initialize() {
  map_ = {
      "11111111111111111111",
      "10000000000000000001",
      "10111101111101111101",
      "10000101000101000001",
      "10110101011101011101",
      "10110100010000000101",
      "10111111010111110101",
      "10000001010000000101",
      "11110101011111110101",
      "10000101000000010101",
      "10111101111111010101",
      "10100000000100010101",
      "10101111110101110101",
      "10100010000100000101",
      "10111010111111110101",
      "10000010000000000101",
      "10111111101111110101",
      "10000000001000000001",
      "10000000000000000001",
      "11111111111111111111",
  };

  mapH_ = static_cast<int>(map_.size());
  mapW_ = static_cast<int>(map_.front().size());

  weaponDefs_.emplace("Pistol", WeaponDef{"Pistol", 28, 4.5f, 14, 84, 1.0f, 0.012f, 1, 0, 18.0f});
  weaponDefs_.emplace("SMG", WeaponDef{"SMG", 16, 10.5f, 30, 180, 1.5f, 0.02f, 1, 700, 16.0f});
  weaponDefs_.emplace("Rifle", WeaponDef{"Rifle", 34, 7.0f, 25, 150, 1.8f, 0.009f, 1, 1200, 22.0f});
  weaponDefs_.emplace("Shotgun", WeaponDef{"Shotgun", 12, 1.2f, 8, 56, 2.1f, 0.055f, 8, 1500, 12.0f});
  weaponDefs_.emplace("Sniper", WeaponDef{"Sniper", 95, 1.0f, 5, 35, 2.3f, 0.004f, 1, 2200, 30.0f});

  ResetRun();
}

void FpsGame::ResetRun() {
  player_ = Player{};
  player_.cash = 1000;
  player_.activeSlot = 1;

  wave_ = 1;
  slots_.clear();
  owned_.clear();
  weaponStates_.clear();

  BuyWeapon("Pistol");
  slots_[1] = "Pistol";
  SpawnWave();
}

void FpsGame::SpawnWave() {
  enemies_.clear();

  std::mt19937 rng(static_cast<unsigned int>(wave_ * 1337 + 77));
  std::uniform_real_distribution<float> distX(1.2f, static_cast<float>(mapW_) - 2.0f);
  std::uniform_real_distribution<float> distY(1.2f, static_cast<float>(mapH_) - 2.0f);

  const int count = 7 + wave_ * 2;
  for (int i = 0; i < count; ++i) {
    Enemy e;
    e.maxHp = 40 + wave_ * 8;
    e.hp = e.maxHp;
    e.speed = 0.9f + wave_ * 0.07f;
    e.attackCooldown = 0.3f + static_cast<float>(i % 4) * 0.2f;

    for (int tries = 0; tries < 150; ++tries) {
      const float x = distX(rng);
      const float y = distY(rng);
      if (!IsWall(x, y) && Dist(player_.x, player_.y, x, y) > 4.5f) {
        e.x = x;
        e.y = y;
        break;
      }
    }

    enemies_.push_back(e);
  }
}

void FpsGame::Update(float dt) {
  if (player_.health <= 0) {
    quit_ = true;
    return;
  }

  auto activeIt = slots_.find(player_.activeSlot);
  if (activeIt != slots_.end()) {
    auto& ws = weaponStates_.at(activeIt->second);
    ws.shootCooldown = std::max(0.0f, ws.shootCooldown - dt);
    if (ws.reloadTimer > 0.0f) {
      ws.reloadTimer = std::max(0.0f, ws.reloadTimer - dt);
      if (ws.reloadTimer == 0.0f) {
        const int need = ws.def.magSize - ws.magAmmo;
        const int take = std::min(need, ws.reserveAmmo);
        ws.magAmmo += take;
        ws.reserveAmmo -= take;
      }
    }
  }

  MovePlayer(dt);
  UpdateEnemies(dt);

  bool allDead = true;
  for (const auto& e : enemies_) {
    if (e.alive) {
      allDead = false;
      break;
    }
  }

  if (allDead) {
    ++wave_;
    player_.cash += 300 + wave_ * 20;
    SpawnWave();
  }
}

void FpsGame::MovePlayer(float dt) {
  const float speed = sprint_ ? 3.8f : 2.8f;
  const float step = speed * dt;

  const float sinDir = std::sin(player_.dir);
  const float cosDir = std::cos(player_.dir);

  const float nx = player_.x + (cosDir * static_cast<float>(moveForward_) - sinDir * static_cast<float>(moveStrafe_)) * step;
  const float ny = player_.y + (sinDir * static_cast<float>(moveForward_) + cosDir * static_cast<float>(moveStrafe_)) * step;

  if (CanMove(nx, player_.y)) player_.x = nx;
  if (CanMove(player_.x, ny)) player_.y = ny;
}

void FpsGame::UpdateEnemies(float dt) {
  for (auto& e : enemies_) {
    if (!e.alive) continue;

    const float dx = player_.x - e.x;
    const float dy = player_.y - e.y;
    const float d = std::sqrt(dx * dx + dy * dy);

    if (d > 0.8f) {
      const float vx = (dx / d) * e.speed * dt;
      const float vy = (dy / d) * e.speed * dt;
      if (!IsWall(e.x + vx, e.y)) e.x += vx;
      if (!IsWall(e.x, e.y + vy)) e.y += vy;
    }

    e.attackCooldown -= dt;
    if (d < 0.95f && e.attackCooldown <= 0.0f) {
      player_.health -= (6 + wave_);
      e.attackCooldown = 0.55f;
    }
  }
}

void FpsGame::AddLook(float yawDelta) {
  player_.dir = WrapAngle(player_.dir + yawDelta);
}

void FpsGame::HandleCommand(char key) {
  switch (key) {
  case 'x': quit_ = true; return;
  case 'i': moveForward_ = 1; break;
  case 'k': moveForward_ = -1; break;
  case 'j': moveStrafe_ = -1; break;
  case 'l': moveStrafe_ = 1; break;
  case 'u': sprint_ = !sprint_; break;
  case 'q': player_.dir = WrapAngle(player_.dir - 0.2f); break;
  case 'e': player_.dir = WrapAngle(player_.dir + 0.2f); break;
  case 'f': Fire(); break;
  case 'r': Reload(); break;
  case 'b': BuyWeapon("SMG"); break;
  case 'n': BuyWeapon("Rifle"); break;
  case 'm': BuyWeapon("Shotgun"); break;
  case 'v': BuyWeapon("Sniper"); break;
  case '1': case '2': case '3': case '4': case '5': SelectSlot(key - '0'); break;
  default: break;
  }

  if (key == '0') {
    moveForward_ = 0;
    moveStrafe_ = 0;
  }
}

void FpsGame::Fire() {
  auto activeIt = slots_.find(player_.activeSlot);
  if (activeIt == slots_.end()) return;

  auto& ws = weaponStates_.at(activeIt->second);
  if (ws.reloadTimer > 0.0f || ws.shootCooldown > 0.0f || ws.magAmmo <= 0) return;

  ws.magAmmo -= 1;
  ws.shootCooldown = 1.0f / ws.def.fireRate;

  for (int p = 0; p < ws.def.pellets; ++p) {
    const int idx = FindTargetIndex();
    if (idx < 0) continue;

    auto& enemy = enemies_[static_cast<size_t>(idx)];
    enemy.hp -= ws.def.damage;
    if (enemy.hp <= 0 && enemy.alive) {
      AwardKill(enemy);
    } else if (enemy.alive) {
      player_.score += 10;
    }
  }
}

void FpsGame::Reload() {
  auto activeIt = slots_.find(player_.activeSlot);
  if (activeIt == slots_.end()) return;

  auto& ws = weaponStates_.at(activeIt->second);
  if (ws.reloadTimer > 0.0f || ws.magAmmo == ws.def.magSize || ws.reserveAmmo <= 0) return;
  ws.reloadTimer = ws.def.reloadSeconds;
}

void FpsGame::BuyWeapon(const std::string& name) {
  const auto defIt = weaponDefs_.find(name);
  if (defIt == weaponDefs_.end()) return;

  const auto& def = defIt->second;
  if (!Has(owned_, name)) {
    if (player_.cash < def.price) return;

    player_.cash -= def.price;
    owned_.push_back(name);
    weaponStates_[name] = WeaponState{def, def.magSize, def.maxReserve / 2, 0.0f, 0.0f};

    for (int slot = 1; slot <= 5; ++slot) {
      if (!slots_.contains(slot)) {
        slots_[slot] = name;
        player_.activeSlot = slot;
        break;
      }
    }
  } else {
    for (const auto& [slot, weaponName] : slots_) {
      if (weaponName == name) player_.activeSlot = slot;
    }
  }
}

void FpsGame::SelectSlot(int slot) {
  if (slots_.contains(slot)) player_.activeSlot = slot;
}

void FpsGame::AwardKill(Enemy& enemy) {
  enemy.alive = false;
  player_.score += 100;
  player_.cash += 250;
}

int FpsGame::FindTargetIndex() const {
  int best = -1;
  float bestDist = 1e9f;

  for (size_t i = 0; i < enemies_.size(); ++i) {
    const auto& e = enemies_[i];
    if (!e.alive) continue;

    const float dx = e.x - player_.x;
    const float dy = e.y - player_.y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    const float angle = std::atan2(dy, dx);
    const float delta = std::fabs(WrapAngle(angle - player_.dir));

    if (delta < 0.1f && dist < bestDist) {
      best = static_cast<int>(i);
      bestDist = dist;
    }
  }

  return best;
}

bool FpsGame::IsWall(float x, float y) const {
  const int gx = static_cast<int>(std::floor(x));
  const int gy = static_cast<int>(std::floor(y));
  if (gx < 0 || gy < 0 || gx >= mapW_ || gy >= mapH_) return true;
  return map_[static_cast<size_t>(gy)][static_cast<size_t>(gx)] == '1';
}

bool FpsGame::CanMove(float x, float y) const {
  constexpr float r = 0.22f;
  return !IsWall(x - r, y - r) && !IsWall(x + r, y - r) && !IsWall(x - r, y + r) && !IsWall(x + r, y + r);
}

std::string FpsGame::HudLine() const {
  std::string weapon = "None";
  std::string ammo = "-";

  auto slotIt = slots_.find(player_.activeSlot);
  if (slotIt != slots_.end()) {
    weapon = slotIt->second;
    const auto& ws = weaponStates_.at(weapon);
    std::ostringstream a;
    a << ws.magAmmo << "/" << ws.reserveAmmo;
    ammo = a.str();
  }

  std::ostringstream ss;
  ss << "HP:" << player_.health
     << " Cash:$" << player_.cash
     << " Score:" << player_.score
     << " Wave:" << wave_
     << " Weapon:" << weapon
     << " Ammo:" << ammo
     << " Pos(" << player_.x << "," << player_.y << ")"
     << " Dir:" << player_.dir;
  return ss.str();
}

} // namespace Game
