#include "Game/FpsVisualGame.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <sstream>

namespace {
constexpr float kPi = 3.1415926535f;

float Wrap(float a) {
  while (a > kPi) a -= kPi * 2.0f;
  while (a < -kPi) a += kPi * 2.0f;
  return a;
}

float Dist(float x1, float y1, float x2, float y2) {
  const float dx = x1 - x2;
  const float dy = y1 - y2;
  return std::sqrt(dx * dx + dy * dy);
}

std::uint32_t Shade(std::uint32_t c, float f) {
  f = std::clamp(f, 0.08f, 1.4f);
  const int r = static_cast<int>(((c >> 16) & 255) * f);
  const int g = static_cast<int>(((c >> 8) & 255) * f);
  const int b = static_cast<int>((c & 255) * f);
  return (static_cast<std::uint32_t>(std::clamp(r, 0, 255)) << 16) |
         (static_cast<std::uint32_t>(std::clamp(g, 0, 255)) << 8) |
         static_cast<std::uint32_t>(std::clamp(b, 0, 255));
}

bool Has(const std::vector<std::string>& v, const std::string& s) {
  return std::find(v.begin(), v.end(), s) != v.end();
}

} // namespace

namespace Game {

void FpsVisualGame::Initialize() {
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

  weaponDefs_.clear();
  weaponStates_.clear();
  slots_.clear();
  owned_.clear();

  weaponDefs_.emplace("Pistol", WeaponDef{"Pistol", 28, 4.5f, 14, 84, 1.0f, 0.012f, 1, 0, 18.0f});
  weaponDefs_.emplace("SMG", WeaponDef{"SMG", 16, 10.5f, 30, 180, 1.5f, 0.02f, 1, 700, 16.0f});
  weaponDefs_.emplace("Rifle", WeaponDef{"Rifle", 34, 7.0f, 25, 150, 1.8f, 0.009f, 1, 1200, 22.0f});
  weaponDefs_.emplace("Shotgun", WeaponDef{"Shotgun", 12, 1.2f, 8, 56, 2.1f, 0.055f, 8, 1500, 12.0f});
  weaponDefs_.emplace("Sniper", WeaponDef{"Sniper", 95, 1.0f, 5, 35, 2.3f, 0.004f, 1, 2200, 30.0f});

  px_ = 1.5f;
  py_ = 1.5f;
  dir_ = 0.0f;
  health_ = 100;
  score_ = 0;
  cash_ = 1000;
  wave_ = 1;

  menuOpen_ = false;
  shopOpen_ = false;
  menuIndex_ = 2;
  requestQuit_ = false;

  activeSlot_ = 1;
  BuyWeapon("Pistol");
  slots_[1] = "Pistol";

  ApplyQuality(Quality::High);
  SpawnWave();
}

void FpsVisualGame::Resize(int width, int height) {
  renderW_ = std::max(320, width);
  renderH_ = std::max(220, height);
  depth_.assign(static_cast<size_t>(renderW_), 9999.0f);
}

void FpsVisualGame::ApplyQuality(Quality q) {
  quality_ = q;
  switch (quality_) {
    case Quality::Low:
      rayCount_ = 220;
      maxViewDist_ = 17.0f;
      enemySpeedScale_ = 0.9f;
      break;
    case Quality::Medium:
      rayCount_ = 320;
      maxViewDist_ = 21.0f;
      enemySpeedScale_ = 1.0f;
      break;
    case Quality::High:
      rayCount_ = 480;
      maxViewDist_ = 25.0f;
      enemySpeedScale_ = 1.05f;
      break;
    case Quality::Ultra:
      rayCount_ = 720;
      maxViewDist_ = 30.0f;
      enemySpeedScale_ = 1.1f;
      break;
  }
}

bool FpsVisualGame::IsWall(float x, float y) const {
  const int gx = static_cast<int>(std::floor(x));
  const int gy = static_cast<int>(std::floor(y));
  if (gx < 0 || gy < 0 || gx >= mapW_ || gy >= mapH_) return true;
  return map_[static_cast<size_t>(gy)][static_cast<size_t>(gx)] == '1';
}

float FpsVisualGame::CastRay(float angle) const {
  const float sinA = std::sin(angle);
  const float cosA = std::cos(angle);
  for (float d = 0.0f; d < maxViewDist_; d += 0.02f) {
    const float x = px_ + cosA * d;
    const float y = py_ + sinA * d;
    if (IsWall(x, y)) return d;
  }
  return maxViewDist_;
}

void FpsVisualGame::SpawnWave() {
  enemies_.clear();
  pickups_.clear();

  std::mt19937 rng(static_cast<unsigned int>(wave_ * 7231 + 77));
  std::uniform_real_distribution<float> distX(1.3f, static_cast<float>(mapW_) - 1.3f);
  std::uniform_real_distribution<float> distY(1.3f, static_cast<float>(mapH_) - 1.3f);

  const int count = 4 + wave_ * 2;
  for (int i = 0; i < count; ++i) {
    Enemy e;
    e.hp = 40 + wave_ * 8;

    for (int t = 0; t < 120; ++t) {
      const float x = distX(rng);
      const float y = distY(rng);
      if (!IsWall(x, y) && Dist(x, y, px_, py_) > 4.5f) {
        e.x = x;
        e.y = y;
        break;
      }
    }

    enemies_.push_back(e);
  }

  for (int i = 0; i < 2; ++i) {
    Pickup p;
    p.medkit = (i == 1);
    for (int t = 0; t < 120; ++t) {
      const float x = distX(rng);
      const float y = distY(rng);
      if (!IsWall(x, y) && Dist(x, y, px_, py_) > 3.0f) {
        p.x = x;
        p.y = y;
        break;
      }
    }
    pickups_.push_back(p);
  }
}

int FpsVisualGame::FindTarget(float aimAngle, float maxRange) const {
  int best = -1;
  float bestDist = 1e9f;

  for (size_t i = 0; i < enemies_.size(); ++i) {
    const auto& e = enemies_[i];
    if (!e.alive) continue;

    const float dx = e.x - px_;
    const float dy = e.y - py_;
    const float d = std::sqrt(dx * dx + dy * dy);
    const float a = Wrap(std::atan2(dy, dx) - aimAngle);

    if (d <= maxRange && std::fabs(a) < 0.09f && d < bestDist) {
      best = static_cast<int>(i);
      bestDist = d;
    }
  }

  return best;
}

void FpsVisualGame::FireCurrentWeapon() {
  const auto* def = CurrentWeaponDef();
  if (!def) return;

  auto& ws = weaponStates_.at(def->name);
  if (ws.reloadCd > 0.0f || ws.shootCd > 0.0f || ws.magAmmo <= 0) return;

  ws.magAmmo--;
  ws.shootCd = 1.0f / ws.def.fireRate;

  for (int p = 0; p < ws.def.pellets; ++p) {
    const float spreadOffset = (static_cast<float>(p) - (ws.def.pellets * 0.5f)) * ws.def.spread;
    const int idx = FindTarget(dir_ + spreadOffset, ws.def.range);
    if (idx < 0) continue;

    auto& e = enemies_[static_cast<size_t>(idx)];
    e.hp -= ws.def.damage;
    if (e.hp <= 0 && e.alive) {
      e.alive = false;
      score_ += 100;
      cash_ += 250;
      if ((idx % 3) == 0) {
        pickups_.push_back(Pickup{e.x, e.y, (idx % 2) == 0});
      }
    } else if (e.alive) {
      score_ += 10;
    }
  }
}

void FpsVisualGame::BuyWeapon(const std::string& name) {
  const auto it = weaponDefs_.find(name);
  if (it == weaponDefs_.end()) return;

  const auto& def = it->second;
  if (!Has(owned_, name)) {
    if (cash_ < def.price) return;
    cash_ -= def.price;
    owned_.push_back(name);
    weaponStates_[name] = WeaponState{def, def.magSize, def.maxReserve / 2, 0.0f, 0.0f};

    for (int slot = 1; slot <= 5; ++slot) {
      if (!slots_.contains(slot)) {
        slots_[slot] = name;
        activeSlot_ = slot;
        break;
      }
    }
  } else {
    for (const auto& [slot, weapon] : slots_) {
      if (weapon == name) {
        activeSlot_ = slot;
        break;
      }
    }
  }
}

void FpsVisualGame::SelectSlot(int slot) {
  if (slots_.contains(slot)) activeSlot_ = slot;
}

const FpsVisualGame::WeaponDef* FpsVisualGame::CurrentWeaponDef() const {
  const auto it = slots_.find(activeSlot_);
  if (it == slots_.end()) return nullptr;
  const auto defIt = weaponDefs_.find(it->second);
  if (defIt == weaponDefs_.end()) return nullptr;
  return &defIt->second;
}

int FpsVisualGame::GetCurrentAmmo() const {
  const auto* def = CurrentWeaponDef();
  if (!def) return 0;
  const auto it = weaponStates_.find(def->name);
  if (it == weaponStates_.end()) return 0;
  return it->second.magAmmo;
}

int FpsVisualGame::GetCurrentReserve() const {
  const auto* def = CurrentWeaponDef();
  if (!def) return 0;
  const auto it = weaponStates_.find(def->name);
  if (it == weaponStates_.end()) return 0;
  return it->second.reserveAmmo;
}

void FpsVisualGame::HandleMenus(const VisualInput& input) {
  if (input.toggleMenu) {
    menuOpen_ = !menuOpen_;
    shopOpen_ = false;
  }
  if (input.toggleShop) {
    shopOpen_ = !shopOpen_;
    menuOpen_ = false;
  }

  if (menuOpen_) {
    if (input.menuPrev) {
      menuIndex_ = std::max(0, menuIndex_ - 1);
    }
    if (input.menuNext) {
      menuIndex_ = std::min(4, menuIndex_ + 1);
    }
    if (input.selectSlot >= 1 && input.selectSlot <= 5) {
      menuIndex_ = input.selectSlot - 1;
      if (menuIndex_ == 0) ApplyQuality(Quality::Low);
      if (menuIndex_ == 1) ApplyQuality(Quality::Medium);
      if (menuIndex_ == 2) ApplyQuality(Quality::High);
      if (menuIndex_ == 3) ApplyQuality(Quality::Ultra);
      if (menuIndex_ == 4) requestQuit_ = true;
    }
    if (input.menuApply) {
      if (menuIndex_ == 0) ApplyQuality(Quality::Low);
      if (menuIndex_ == 1) ApplyQuality(Quality::Medium);
      if (menuIndex_ == 2) ApplyQuality(Quality::High);
      if (menuIndex_ == 3) ApplyQuality(Quality::Ultra);
      if (menuIndex_ == 4) requestQuit_ = true;
    }
  }
}

void FpsVisualGame::Update(float dt, const VisualInput& input) {
  HandleMenus(input);
  if (input.quitNow) { requestQuit_ = true; }
  if (requestQuit_) return;
  if (menuOpen_ || shopOpen_) {
    if (shopOpen_) {
      if (input.buySmg) BuyWeapon("SMG");
      if (input.buyRifle) BuyWeapon("Rifle");
      if (input.buyShotgun) BuyWeapon("Shotgun");
      if (input.buySniper) BuyWeapon("Sniper");
      if (input.selectSlot >= 1 && input.selectSlot <= 5) SelectSlot(input.selectSlot);
    }
    return;
  }

  dir_ = Wrap(dir_ + input.mouseDeltaX * 0.0028f);

  if (input.qualityDown) {
    if (quality_ == Quality::Ultra) ApplyQuality(Quality::High);
    else if (quality_ == Quality::High) ApplyQuality(Quality::Medium);
    else if (quality_ == Quality::Medium) ApplyQuality(Quality::Low);
  }
  if (input.qualityUp) {
    if (quality_ == Quality::Low) ApplyQuality(Quality::Medium);
    else if (quality_ == Quality::Medium) ApplyQuality(Quality::High);
    else if (quality_ == Quality::High) ApplyQuality(Quality::Ultra);
  }

  if (input.buySmg) BuyWeapon("SMG");
  if (input.buyRifle) BuyWeapon("Rifle");
  if (input.buyShotgun) BuyWeapon("Shotgun");
  if (input.buySniper) BuyWeapon("Sniper");
  if (input.selectSlot >= 1 && input.selectSlot <= 5) SelectSlot(input.selectSlot);

  const auto* def = CurrentWeaponDef();
  if (def) {
    auto& ws = weaponStates_.at(def->name);
    ws.shootCd = std::max(0.0f, ws.shootCd - dt);
    if (ws.reloadCd > 0.0f) {
      ws.reloadCd = std::max(0.0f, ws.reloadCd - dt);
      if (ws.reloadCd <= 0.0f) {
        const int needed = ws.def.magSize - ws.magAmmo;
        const int take = std::min(needed, ws.reserveAmmo);
        ws.magAmmo += take;
        ws.reserveAmmo -= take;
      }
    }

    if (input.reload && ws.reloadCd <= 0.0f && ws.magAmmo < ws.def.magSize && ws.reserveAmmo > 0) {
      ws.reloadCd = ws.def.reloadSeconds;
    }
  }

  if (input.fire) FireCurrentWeapon();

  const float speed = input.sprint ? 4.0f : 2.8f;
  int f = 0;
  int s = 0;
  if (input.moveForward) f += 1;
  if (input.moveBack) f -= 1;
  if (input.strafeRight) s += 1;
  if (input.strafeLeft) s -= 1;

  const float step = speed * dt;
  const float sinD = std::sin(dir_);
  const float cosD = std::cos(dir_);

  const float nx = px_ + (cosD * static_cast<float>(f) - sinD * static_cast<float>(s)) * step;
  const float ny = py_ + (sinD * static_cast<float>(f) + cosD * static_cast<float>(s)) * step;

  if (!IsWall(nx, py_)) px_ = nx;
  if (!IsWall(px_, ny)) py_ = ny;

  for (auto& p : pickups_) {
    if (Dist(px_, py_, p.x, p.y) < 0.6f) {
      if (p.medkit) {
        health_ = std::min(100, health_ + 25);
      } else {
        for (auto& [name, ws] : weaponStates_) {
          (void)name;
          ws.reserveAmmo = std::min(ws.def.maxReserve, ws.reserveAmmo + std::max(8, ws.def.magSize));
        }
      }
      p.x = -1000.0f;
      p.y = -1000.0f;
    }
  }

  for (auto& e : enemies_) {
    if (!e.alive) continue;
    const float dx = px_ - e.x;
    const float dy = py_ - e.y;
    const float d = std::sqrt(dx * dx + dy * dy);
    if (d > 0.8f) {
      const float baseSpeed = (0.8f + wave_ * 0.05f) * enemySpeedScale_;
      const float vx = (dx / d) * dt * baseSpeed;
      const float vy = (dy / d) * dt * baseSpeed;
      if (!IsWall(e.x + vx, e.y)) e.x += vx;
      if (!IsWall(e.x, e.y + vy)) e.y += vy;
    }
    if (d < 0.95f) {
      health_ -= static_cast<int>(dt * (14 + wave_));
    }
  }

  bool allDead = true;
  for (const auto& e : enemies_) {
    if (e.alive) {
      allDead = false;
      break;
    }
  }
  if (allDead) {
    wave_++;
    cash_ += 300 + wave_ * 20;
    SpawnWave();
  }
}

void FpsVisualGame::Render(std::uint32_t* pixels, int width, int height) {
  if (!pixels || width <= 0 || height <= 0) return;
  if (renderW_ != width || renderH_ != height) Resize(width, height);

  const int half = height / 2;
  for (int y = 0; y < height; ++y) {
    const float t = static_cast<float>(y) / static_cast<float>(height);
    std::uint32_t c = 0;
    if (y < half) {
      const int r = static_cast<int>(12 + t * 40);
      const int g = static_cast<int>(30 + t * 45);
      const int b = static_cast<int>(70 + t * 60);
      c = (static_cast<std::uint32_t>(r) << 16) | (static_cast<std::uint32_t>(g) << 8) | static_cast<std::uint32_t>(b);
    } else {
      const int g = static_cast<int>(28 - (t - 0.5f) * 18);
      c = (15u << 16) | (static_cast<std::uint32_t>(std::max(8, g)) << 8) | 12u;
    }
    for (int x = 0; x < width; ++x) {
      pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)] = c;
    }
  }

  const float fov = 3.1415926535f / 3.0f;
  const int rays = std::min(width, rayCount_);
  const float rayStep = static_cast<float>(width) / static_cast<float>(rays);

  for (int i = 0; i < rays; ++i) {
    const int x = std::clamp(static_cast<int>(i * rayStep), 0, width - 1);
    const float ray = dir_ - fov * 0.5f + (static_cast<float>(i) / static_cast<float>(rays)) * fov;
    float d = CastRay(ray);
    d *= std::cos(ray - dir_);
    depth_[static_cast<size_t>(x)] = d;

    const int wallH = std::min(height, static_cast<int>((height * 0.9f) / std::max(0.05f, d)));
    const int y0 = (height - wallH) / 2;
    const float sh = std::max(0.1f, 1.2f - d * 0.08f);
    const std::uint32_t wall = Shade(0x9B5E4A, sh);

    const int x2 = std::clamp(static_cast<int>((i + 1) * rayStep), x + 1, width);
    for (int xx = x; xx < x2; ++xx) {
      depth_[static_cast<size_t>(xx)] = d;
      for (int y = y0; y < y0 + wallH; ++y) {
        if (y >= 0 && y < height) {
          pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(xx)] = wall;
        }
      }
    }
  }

  struct Sprite {
    float d;
    float a;
    std::uint32_t color;
    bool isEnemy;
  };

  std::vector<Sprite> sprites;
  sprites.reserve(enemies_.size() + pickups_.size());

  for (const auto& e : enemies_) {
    if (!e.alive) continue;
    const float dx = e.x - px_;
    const float dy = e.y - py_;
    const float d = std::sqrt(dx * dx + dy * dy);
    const float a = Wrap(std::atan2(dy, dx) - dir_);
    if (std::fabs(a) < fov * 0.7f) {
      sprites.push_back(Sprite{d, a, 0xDD3355, true});
    }
  }

  for (const auto& p : pickups_) {
    if (p.x < -100.0f) continue;
    const float dx = p.x - px_;
    const float dy = p.y - py_;
    const float d = std::sqrt(dx * dx + dy * dy);
    const float a = Wrap(std::atan2(dy, dx) - dir_);
    if (std::fabs(a) < fov * 0.75f) {
      sprites.push_back(Sprite{d, a, static_cast<std::uint32_t>(p.medkit ? 0x55FF8A : 0xFFD35A), false});
    }
  }

  std::sort(sprites.begin(), sprites.end(), [](const Sprite& a, const Sprite& b) { return a.d > b.d; });

  for (const auto& s : sprites) {
    const int size = std::max(6, std::min(height, static_cast<int>(height / std::max(0.1f, s.d))));
    const int sx = static_cast<int>(((s.a + fov * 0.5f) / fov) * static_cast<float>(width) - size * 0.5f);
    const int sy = half - size / 2;

    for (int px = 0; px < size; ++px) {
      const int x = sx + px;
      if (x < 0 || x >= width) continue;
      if (s.d > depth_[static_cast<size_t>(x)] + 0.15f) continue;

      for (int py = 0; py < size; ++py) {
        const int y = sy + py;
        if (y < 0 || y >= height) continue;
        pixels[static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x)] = s.color;
      }
    }
  }

  const int cx = width / 2;
  const int cy = height / 2;
  for (int i = -10; i <= 10; ++i) {
    if (cx + i >= 0 && cx + i < width) {
      pixels[static_cast<size_t>(cy) * static_cast<size_t>(width) + static_cast<size_t>(cx + i)] = 0xFFFFFF;
    }
    if (cy + i >= 0 && cy + i < height) {
      pixels[static_cast<size_t>(cy + i) * static_cast<size_t>(width) + static_cast<size_t>(cx)] = 0xFFFFFF;
    }
  }

  if (menuOpen_ || shopOpen_) {
    const std::uint32_t overlay = menuOpen_ ? 0x001533 : 0x332200;
    for (int y = height / 5; y < (height * 4) / 5; ++y) {
      for (int x = width / 5; x < (width * 4) / 5; ++x) {
        const auto idx = static_cast<size_t>(y) * static_cast<size_t>(width) + static_cast<size_t>(x);
        pixels[idx] = Shade(overlay, 1.2f);
      }
    }
  }
}


std::vector<std::string> FpsVisualGame::OverlayLines() const {
  std::vector<std::string> lines;
  lines.push_back(HudText());

  if (menuOpen_) {
    lines.push_back("=== SETTINGS MENU ===");
    lines.push_back(std::string(menuIndex_ == 0 ? "> " : "  ") + "1) Quality Low");
    lines.push_back(std::string(menuIndex_ == 1 ? "> " : "  ") + "2) Quality Medium");
    lines.push_back(std::string(menuIndex_ == 2 ? "> " : "  ") + "3) Quality High");
    lines.push_back(std::string(menuIndex_ == 3 ? "> " : "  ") + "4) Quality Ultra");
    lines.push_back(std::string(menuIndex_ == 4 ? "> " : "  ") + "5) Quit Game");
    lines.push_back("Use Up/Down + Enter, or keys 1-5");
  } else if (shopOpen_) {
    lines.push_back("=== SHOP MENU ===");
    lines.push_back("B: SMG  $700");
    lines.push_back("N: Rifle  $1200");
    lines.push_back("M: Shotgun  $1500");
    lines.push_back("V: Sniper  $2200");
  } else {
    lines.push_back("Controls: WASD move, Mouse look, LMB fire, R reload, Shift sprint");
    lines.push_back("Menu: F1/Esc/P settings, Tab/O shop, [ ] quality, 1-5, F10 quit");
  }

  return lines;
}
std::string FpsVisualGame::HudText() const {
  std::ostringstream ss;
  const auto* w = CurrentWeaponDef();
  ss << "Max's Redstone FPS | HP:" << health_
     << " Ammo:" << GetCurrentAmmo() << "/" << GetCurrentReserve()
     << " Score:" << score_
     << " Wave:" << wave_
     << " Cash:$" << cash_
     << " Gun:" << (w ? w->name : "None")
     << " Quality:" << (quality_ == Quality::Low ? "Low" : quality_ == Quality::Medium ? "Medium" : quality_ == Quality::High ? "High" : "Ultra")
     << " | " << (menuOpen_ ? "SETTINGS OPEN (Arrows+Enter)" : (shopOpen_ ? "SHOP OPEN (B/N/M/V,1-5)" : "F1/Esc/P Menu | Tab/O Shop | [ ] Quality | F10 Quit"));
  return ss.str();
}

} // namespace Game






