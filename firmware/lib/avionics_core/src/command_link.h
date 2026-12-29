#pragma once
#include <stddef.h>
#include <stdint.h>

#include "flight_state.h"
#include "siphash.h"

// 地面站送給火箭的無線指令（草案，GO / NO-GO 屬於點火相關程式，修改要經過安全審查）。
//
// 只有這幾種指令。沒有「開傘」「解除保險」或任何會直接打開輸出的指令，也不可以加入。
// GO 只是允許狀態機進入 PAD；之後是否起飛、是否開傘仍由火箭自己的感測器判斷。
namespace avionics {

enum class CommandId : uint8_t {
  Go = 1,          // CONFIG → PAD
  NoGo = 2,        // PAD → CONFIG，起飛後無效
  Buzzer = 3,      // 0 或 1
  Camera = 4,      // 0 或 1：待發射後要不要開相機
  CameraTest = 5,  // 0 或 1：現在先打開相機檢查，不會存起來
  Quality = 6,     // JPEG 品質 8–40，數字越小畫質越好
  Period = 7,      // 在地面時每幾秒送一次遙測，1–5
  Wifi = 8,        // 0 或 1：打開 WiFi 下載紀錄，不會存起來。CONFIG 與 LANDED 有效
};

enum class CommandResult : uint8_t { Applied = 0, WrongState = 1, BadValue = 2, NotReady = 3 };

const char* commandResultName(CommandResult result);

struct Command {
  CommandId id;
  uint8_t value;
};

struct RocketSettings {
  bool buzzer;
  bool camera;
  bool cameraTest;
  uint8_t quality;
  uint8_t periodS;
  bool wifi;
};

RocketSettings defaultRocketSettings();
bool settingsValid(const RocketSettings& settings);

// 火箭端的規則：現在能不能執行這個指令。設定類通過時會直接改 settings。
// ready 是「感測器與記憶卡都正常、箭身靜止直立」，只有 GO 會用到。
CommandResult applyCommand(const Command& command, FlightState state, bool ready,
                           RocketSettings* settings);

// 密碼全是 0 代表沒有設定，整個功能關閉。
bool keyIsSet(const uint8_t (&key)[kSecretKeySize]);

const size_t kCommandSize = 18;
const size_t kStatusSize = 21;

struct RocketStatus {
  uint32_t session;       // 火箭每次開機都不同，錄下來的舊指令就不能重播
  uint16_t lastCounter;   // 最後執行的指令編號，0 = 這次開機還沒有
  CommandResult lastResult;
  FlightState state;
  RocketSettings settings;
};

void encodeStatus(const RocketStatus& in, const uint8_t (&key)[kSecretKeySize], uint8_t* out);
bool decodeStatus(const uint8_t* in, size_t length, const uint8_t (&key)[kSecretKeySize],
                  RocketStatus* out);

// 火箭端：檢查指令是不是自己人送的、是不是新的。
class CommandReceiver {
 public:
  enum class Check { Ignore, Duplicate, New };

  // session 是 0 時一律不接受指令。
  CommandReceiver(const uint8_t (&key)[kSecretKeySize], uint32_t session);
  bool enabled() const { return enabled_; }
  uint32_t session() const { return session_; }
  uint16_t lastCounter() const { return lastCounter_; }

  // Duplicate：同一個指令又收到一次（回覆在半路遺失），只要重新回覆，不可再執行。
  Check receive(const uint8_t* in, size_t length, Command* out);

 private:
  uint8_t key_[kSecretKeySize];
  uint32_t session_;
  uint16_t lastCounter_;
  bool enabled_;
};

// 地面端：送出指令，沒有收到回覆就重送。
class CommandSender {
 public:
  enum class State { Idle, Waiting, Done, NoReply };

  explicit CommandSender(const uint8_t (&key)[kSecretKeySize]);
  bool enabled() const { return enabled_; }

  // 收到的封包是火箭狀態才回傳 true。
  bool onPacket(const uint8_t* in, size_t length, uint32_t nowMs);
  // 最近有收到火箭狀態，才知道要用哪個 session。
  bool linked(uint32_t nowMs) const;
  const RocketStatus& status() const { return status_; }

  // 新的指令會取代還沒完成的舊指令。沒有連上就回傳 false。
  bool request(const Command& command, uint32_t nowMs);
  // 該送的時候寫入 out 並回傳長度，否則回傳 0。
  // rocketListening：剛收完火箭的封包，此時火箭一定在聽。
  size_t poll(uint32_t nowMs, bool rocketListening, uint8_t* out);

  State state() const { return state_; }
  CommandResult result() const { return result_; }  // state 是 Done 才有意義
  const Command& command() const { return command_; }

 private:
  uint8_t key_[kSecretKeySize];
  bool enabled_;
  bool hasStatus_;
  uint32_t statusMs_;
  RocketStatus status_;
  State state_;
  CommandResult result_;
  Command command_;
  uint16_t counter_;  // 這次 session 最後用掉的編號
  uint32_t requestedMs_;
  uint32_t sentMs_;
  bool sentOnce_;
};

}  // namespace avionics
