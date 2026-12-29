#include "ground_menu.h"

#include <stdio.h>

#include "payload_link.h"

namespace avionics {

namespace {

const uint32_t kEditTimeoutMs = 20000;
const uint32_t kGoHoldMs = 2000;
const uint32_t kBounceMs = 30;

struct Item {
  const char* name;
  CommandId id;
  uint8_t low, high;
};

const Item kItems[] = {
    {"BUZZER", CommandId::Buzzer, 0, 1},
    {"CAMERA IN FLIGHT", CommandId::Camera, 0, 1},
    {"CAMERA TEST", CommandId::CameraTest, 0, 1},
    {"CAMERA QUALITY", CommandId::Quality, kMinJpegQuality, kMaxJpegQuality},
    {"RADIO PERIOD", CommandId::Period, 1, 5},
    {"ROCKET WIFI", CommandId::Wifi, 0, 1},
};
const int kPages = 1 + static_cast<int>(sizeof(kItems) / sizeof(kItems[0]));

uint8_t valueOf(CommandId id, const RocketSettings& s) {
  switch (id) {
    case CommandId::Buzzer: return s.buzzer ? 1 : 0;
    case CommandId::Camera: return s.camera ? 1 : 0;
    case CommandId::CameraTest: return s.cameraTest ? 1 : 0;
    case CommandId::Quality: return s.quality;
    case CommandId::Period: return s.periodS;
    case CommandId::Wifi: return s.wifi ? 1 : 0;
    default: return 0;
  }
}

}  // namespace

bool GroundMenu::press(MenuKey key, const RocketSettings& current, bool canEdit, uint32_t nowMs, Command* out) {
  tick(canEdit, nowMs);
  touchedMs_ = nowMs;
  if (!editing_) {
    if (key == MenuKey::Left) page_ = (page_ + kPages - 1) % kPages;
    if (key == MenuKey::Right) page_ = (page_ + 1) % kPages;
    if (key == MenuKey::Ok && page_ > 0 && canEdit) {
      editing_ = true;
      value_ = valueOf(kItems[page_ - 1].id, current);
    }
    return false;
  }
  const Item& item = kItems[page_ - 1];
  if (key == MenuKey::Left && value_ > item.low) --value_;
  if (key == MenuKey::Right && value_ < item.high) ++value_;
  if (key != MenuKey::Ok) return false;
  editing_ = false;
  out->id = item.id;
  out->value = value_;
  return true;
}

void GroundMenu::tick(bool canEdit, uint32_t nowMs) {
  if (editing_ && (!canEdit || nowMs - touchedMs_ >= kEditTimeoutMs)) editing_ = false;
}

bool GroundMenu::editableIn(FlightState state) const {
  if (page_ == 0) return false;
  return state == FlightState::Config ||
         (state == FlightState::Landed && kItems[page_ - 1].id == CommandId::Wifi);
}

const char* GroundMenu::name() const { return page_ == 0 ? "" : kItems[page_ - 1].name; }

void GroundMenu::valueText(const RocketSettings& current, char* out, size_t size) const {
  if (page_ == 0) {
    snprintf(out, size, "%s", "");
    return;
  }
  const Item& item = kItems[page_ - 1];
  const unsigned value = editing_ ? value_ : valueOf(item.id, current);
  if (item.high == 1) {
    snprintf(out, size, "%s", value ? "ON" : "OFF");
  } else {
    snprintf(out, size, item.id == CommandId::Period ? "%u s" : "%u", value);
  }
}

bool GoButton::update(bool pressed, FlightState rocketState, uint32_t nowMs, Command* out) {
  if (pressed != raw_) {
    raw_ = pressed;
    rawMs_ = nowMs;
  }
  if (nowMs - rawMs_ < kBounceMs) return false;  // 接點還在彈跳
  if (!raw_) {
    down_ = false;
    return false;
  }
  if (!down_) {
    down_ = true;
    used_ = false;
    downMs_ = nowMs;
    startState_ = rocketState;  // 用按下那一刻的狀態決定意思
  }
  if (used_) return false;
  out->value = 0;
  if (startState_ == FlightState::Pad) {
    used_ = true;
    out->id = CommandId::NoGo;
    return true;
  }
  if (startState_ == FlightState::Config && rocketState == FlightState::Config && nowMs - downMs_ >= kGoHoldMs) {
    used_ = true;
    out->id = CommandId::Go;
    return true;
  }
  return false;
}

}  // namespace avionics
