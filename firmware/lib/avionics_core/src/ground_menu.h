#pragma once
#include <stddef.h>
#include <stdint.h>

#include "command_link.h"

namespace avionics {

enum class MenuKey { Left, Right, Ok };

// 三顆按鈕的選單。左右換頁；按確認開始修改，左右改數值，再按確認送出。
// 第 0 頁是飛行畫面，其他每頁一個設定。
class GroundMenu {
 public:
  GroundMenu() : page_(0), editing_(false), value_(0), touchedMs_(0) {}

  // current 是火箭回報的設定。回傳 true 代表要送出 out。
  // canEdit：有連上火箭，而且 editableIn() 是 true。
  bool press(MenuKey key, const RocketSettings& current, bool canEdit, uint32_t nowMs, Command* out);
  // 改到一半就走開，超過 20 秒自動放棄，不會送出。
  void tick(bool canEdit, uint32_t nowMs);

  // 這一頁在火箭目前的狀態能不能改。WiFi 落地後也能開，其他只有 CONFIG。
  bool editableIn(FlightState state) const;

  int page() const { return page_; }
  bool editing() const { return editing_; }
  const char* name() const;
  // 修改中顯示新的數值，否則顯示火箭目前的數值。
  void valueText(const RocketSettings& current, char* out, size_t size) const;

 private:
  int page_;
  bool editing_;
  uint8_t value_;
  uint32_t touchedMs_;
};

// GO / NO-GO 共用一顆按鈕。
// 在 CONFIG 要按住 2 秒才送 GO，避免碰到；在 PAD 一按就送 NO-GO，往安全的方向要快。
// 每按一次只做一件事：送出 GO 後不放開，也不會變成 NO-GO。
class GoButton {
 public:
  GoButton() : down_(false), used_(false), raw_(false), rawMs_(0), downMs_(0), startState_(FlightState::Boot) {}

  bool update(bool pressed, FlightState rocketState, uint32_t nowMs, Command* out);
  bool holdingForGo() const { return down_ && !used_ && startState_ == FlightState::Config; }

 private:
  bool down_;
  bool used_;
  bool raw_;
  uint32_t rawMs_;
  uint32_t downMs_;
  FlightState startState_;
};

}  // namespace avionics
