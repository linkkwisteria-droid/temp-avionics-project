#include "command_link.h"

#include <string.h>

#include "payload_link.h"

namespace avionics {

namespace {

const uint8_t kCommandMagic = 0x43;  // 'C'
const uint8_t kStatusMagic = 0x53;   // 'S'
const uint8_t kVersion = 1;
const size_t kTagSize = 8;
const uint32_t kStatusFreshMs = 15000;
const uint32_t kRetryMs = 700;
const uint32_t kGiveUpMs = 8000;

void put16(uint8_t* p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>(v >> 8);
}
void put32(uint8_t* p, uint32_t v) {
  put16(p, static_cast<uint16_t>(v & 0xFFFF));
  put16(p + 2, static_cast<uint16_t>(v >> 16));
}
uint16_t get16(const uint8_t* p) {
  return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}
uint32_t get32(const uint8_t* p) {
  return static_cast<uint32_t>(get16(p)) | (static_cast<uint32_t>(get16(p + 2)) << 16);
}

// 驗證碼放在封包最後，涵蓋前面的全部內容（包含 magic，所以兩種封包不能互相冒充）。
void sign(uint8_t* packet, size_t size, const uint8_t (&key)[kSecretKeySize]) {
  uint64_t tag = sipHash24(key, packet, size - kTagSize);
  for (size_t i = 0; i < kTagSize; ++i, tag >>= 8) {
    packet[size - kTagSize + i] = static_cast<uint8_t>(tag & 0xFF);
  }
}

bool authentic(const uint8_t* packet, size_t size, const uint8_t (&key)[kSecretKeySize]) {
  uint64_t tag = sipHash24(key, packet, size - kTagSize);
  uint8_t difference = 0;
  for (size_t i = 0; i < kTagSize; ++i, tag >>= 8) {
    difference |= static_cast<uint8_t>(packet[size - kTagSize + i] ^ static_cast<uint8_t>(tag & 0xFF));
  }
  return difference == 0;
}

}  // namespace

const char* commandResultName(CommandResult result) {
  switch (result) {
    case CommandResult::Applied: return "OK";
    case CommandResult::WrongState: return "WRONG STATE";
    case CommandResult::BadValue: return "BAD VALUE";
    case CommandResult::NotReady: return "NOT READY";
  }
  return "?";
}

RocketSettings defaultRocketSettings() { return {true, true, false, 12, 1, false}; }

bool settingsValid(const RocketSettings& s) {
  return s.quality >= kMinJpegQuality && s.quality <= kMaxJpegQuality && s.periodS >= 1 && s.periodS <= 5;
}

CommandResult applyCommand(const Command& c, FlightState state, bool ready, RocketSettings* settings) {
  if (c.id == CommandId::NoGo) {
    return state == FlightState::Pad ? CommandResult::Applied : CommandResult::WrongState;
  }
  if (c.id == CommandId::Wifi) {
    // 落地後也能開，這樣不用開蓋就能下載。
    if (state != FlightState::Config && state != FlightState::Landed) return CommandResult::WrongState;
    if (c.value > 1) return CommandResult::BadValue;
    settings->wifi = c.value != 0;
    return CommandResult::Applied;
  }
  // 其他指令全部只在 CONFIG 有效，進入 PAD 後就不能再改設定。
  if (state != FlightState::Config) return CommandResult::WrongState;
  // WiFi 開著時不能待發射（D02）：要人先關掉，不自動關，才不會中斷下載。
  if (c.id == CommandId::Go) return ready && !settings->wifi ? CommandResult::Applied : CommandResult::NotReady;

  RocketSettings next = *settings;
  switch (c.id) {
    case CommandId::Buzzer: next.buzzer = c.value != 0; break;
    case CommandId::Camera: next.camera = c.value != 0; break;
    case CommandId::CameraTest: next.cameraTest = c.value != 0; break;
    case CommandId::Quality: next.quality = c.value; break;
    case CommandId::Period: next.periodS = c.value; break;
    default: return CommandResult::BadValue;
  }
  const bool isSwitch = c.id == CommandId::Buzzer || c.id == CommandId::Camera || c.id == CommandId::CameraTest;
  if ((isSwitch && c.value > 1) || !settingsValid(next)) return CommandResult::BadValue;
  *settings = next;
  return CommandResult::Applied;
}

bool keyIsSet(const uint8_t (&key)[kSecretKeySize]) {
  for (size_t i = 0; i < kSecretKeySize; ++i) {
    if (key[i] != 0) return true;
  }
  return false;
}

void encodeStatus(const RocketStatus& in, const uint8_t (&key)[kSecretKeySize], uint8_t* out) {
  out[0] = kStatusMagic;
  out[1] = kVersion;
  put32(out + 2, in.session);
  put16(out + 6, in.lastCounter);
  out[8] = static_cast<uint8_t>(in.lastResult);
  out[9] = static_cast<uint8_t>(in.state);
  out[10] = static_cast<uint8_t>((in.settings.buzzer ? 1 : 0) | (in.settings.camera ? 2 : 0) |
                                 (in.settings.cameraTest ? 4 : 0) | (in.settings.wifi ? 8 : 0));
  out[11] = in.settings.quality;
  out[12] = in.settings.periodS;
  sign(out, kStatusSize, key);
}

bool decodeStatus(const uint8_t* in, size_t length, const uint8_t (&key)[kSecretKeySize],
                  RocketStatus* out) {
  if (length != kStatusSize || in[0] != kStatusMagic || in[1] != kVersion) return false;
  if (!authentic(in, length, key)) return false;
  if (in[8] > static_cast<uint8_t>(CommandResult::NotReady) || in[9] >= kFlightStateCount) return false;
  out->session = get32(in + 2);
  out->lastCounter = get16(in + 6);
  out->lastResult = static_cast<CommandResult>(in[8]);
  out->state = static_cast<FlightState>(in[9]);
  out->settings = {(in[10] & 1) != 0, (in[10] & 2) != 0, (in[10] & 4) != 0, in[11], in[12],
                   (in[10] & 8) != 0};
  return true;
}

CommandReceiver::CommandReceiver(const uint8_t (&key)[kSecretKeySize], uint32_t session)
    : session_(session), lastCounter_(0), enabled_(keyIsSet(key) && session != 0) {
  memcpy(key_, key, kSecretKeySize);
}

CommandReceiver::Check CommandReceiver::receive(const uint8_t* in, size_t length, Command* out) {
  if (!enabled_ || length != kCommandSize || in[0] != kCommandMagic || in[1] != kVersion) return Check::Ignore;
  if (!authentic(in, length, key_)) return Check::Ignore;
  if (get32(in + 2) != session_) return Check::Ignore;
  const uint16_t counter = get16(in + 6);
  if (counter == 0 || counter < lastCounter_) return Check::Ignore;  // 比較舊的指令，可能是重播
  if (counter == lastCounter_) return Check::Duplicate;
  lastCounter_ = counter;
  out->id = static_cast<CommandId>(in[8]);
  out->value = in[9];
  return Check::New;
}

CommandSender::CommandSender(const uint8_t (&key)[kSecretKeySize])
    : enabled_(keyIsSet(key)), hasStatus_(false), statusMs_(0), status_(), state_(State::Idle),
      result_(CommandResult::Applied), command_(), counter_(0), requestedMs_(0), sentMs_(0), sentOnce_(false) {
  memcpy(key_, key, kSecretKeySize);
}

bool CommandSender::onPacket(const uint8_t* in, size_t length, uint32_t nowMs) {
  RocketStatus next;
  if (!enabled_ || !decodeStatus(in, length, key_, &next)) return false;
  if (!hasStatus_ || next.session != status_.session) {
    // 火箭重開機了：編號重新開始，還在等的指令作廢，不可以自動補送。
    if (state_ == State::Waiting) state_ = State::NoReply;
    counter_ = 0;
  } else if (next.lastCounter < status_.lastCounter) {
    return true;  // 比已知的還舊，不採用
  }
  status_ = next;
  statusMs_ = nowMs;
  hasStatus_ = true;
  if (state_ == State::Waiting && next.lastCounter == counter_) {
    result_ = next.lastResult;
    state_ = State::Done;
  }
  if (next.lastCounter > counter_) counter_ = next.lastCounter;  // 地面站自己重開機過
  return true;
}

bool CommandSender::linked(uint32_t nowMs) const {
  return hasStatus_ && nowMs - statusMs_ < kStatusFreshMs;
}

bool CommandSender::request(const Command& command, uint32_t nowMs) {
  if (!enabled_ || !linked(nowMs) || counter_ == 0xFFFF) return false;
  ++counter_;
  command_ = command;
  requestedMs_ = nowMs;
  sentOnce_ = false;
  state_ = State::Waiting;
  return true;
}

size_t CommandSender::poll(uint32_t nowMs, bool rocketListening, uint8_t* out) {
  if (state_ != State::Waiting) return 0;
  if (nowMs - requestedMs_ >= kGiveUpMs) {
    state_ = State::NoReply;
    return 0;
  }
  if (sentOnce_ && !rocketListening && nowMs - sentMs_ < kRetryMs) return 0;
  sentOnce_ = true;
  sentMs_ = nowMs;
  out[0] = kCommandMagic;
  out[1] = kVersion;
  put32(out + 2, status_.session);
  put16(out + 6, counter_);
  out[8] = static_cast<uint8_t>(command_.id);
  out[9] = command_.value;
  sign(out, kCommandSize, key_);
  return kCommandSize;
}

}  // namespace avionics
