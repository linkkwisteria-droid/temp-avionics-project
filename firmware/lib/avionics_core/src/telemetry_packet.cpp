#include "telemetry_packet.h"

#include <stdio.h>

#include "crc16.h"
#include "units.h"

namespace avionics {

namespace {

// 自己逐 byte 寫入，不直接複製 struct：編譯器可能在 struct 中間塞空白，
// 不同晶片的 byte 順序也可能不同，直接複製會讓兩邊對不起來。
void putU16(uint8_t* p, uint16_t v) {
  p[0] = static_cast<uint8_t>(v & 0xFF);
  p[1] = static_cast<uint8_t>(v >> 8);
}
void putU32(uint8_t* p, uint32_t v) {
  putU16(p, static_cast<uint16_t>(v & 0xFFFF));
  putU16(p + 2, static_cast<uint16_t>(v >> 16));
}
uint16_t getU16(const uint8_t* p) {
  return static_cast<uint16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}
uint32_t getU32(const uint8_t* p) {
  return static_cast<uint32_t>(getU16(p)) | (static_cast<uint32_t>(getU16(p + 2)) << 16);
}
int32_t getI32(const uint8_t* p) { return static_cast<int32_t>(getU32(p)); }
int16_t getI16(const uint8_t* p) { return static_cast<int16_t>(getU16(p)); }

const size_t kCrcOffset = kPacketSize - 2;

}  // namespace

const char* decodeResultName(DecodeResult result) {
  switch (result) {
    case DecodeResult::Ok: return "ok";
    case DecodeResult::WrongSize: return "wrong_size";
    case DecodeResult::WrongMagic: return "wrong_magic";
    case DecodeResult::WrongVersion: return "wrong_version";
    case DecodeResult::BadCrc: return "bad_crc";
    case DecodeResult::BadState: return "bad_state";
  }
  return "unknown";
}

void encodeTelemetry(const TelemetryData& in, uint8_t* out) {
  out[0] = kPacketMagic;
  out[1] = kPacketVersion;
  putU16(out + 2, in.sequence);
  putU32(out + 4, in.timeMs);
  out[8] = static_cast<uint8_t>(in.state);
  putU16(out + 9, in.flags);
  putU16(out + 11, static_cast<uint16_t>(toScaledInt16(in.altitudeM, 10.0f)));
  putU16(out + 13, static_cast<uint16_t>(toScaledInt16(in.velocityMps, 10.0f)));
  putU16(out + 15, static_cast<uint16_t>(toScaledInt16(in.accelG, 100.0f)));
  putU16(out + 17, in.batteryMv);
  putU32(out + 19, static_cast<uint32_t>(in.latitudeE7));
  putU32(out + 23, static_cast<uint32_t>(in.longitudeE7));
  out[27] = in.satellites;
  putU16(out + kCrcOffset, crc16(out, kCrcOffset));
}

DecodeResult decodeTelemetry(const uint8_t* in, size_t length, TelemetryData* out) {
  if (length != kPacketSize) return DecodeResult::WrongSize;
  if (in[0] != kPacketMagic) return DecodeResult::WrongMagic;
  if (crc16(in, kCrcOffset) != getU16(in + kCrcOffset)) return DecodeResult::BadCrc;
  if (in[1] != kPacketVersion) return DecodeResult::WrongVersion;
  if (in[8] >= kFlightStateCount) return DecodeResult::BadState;

  out->sequence = getU16(in + 2);
  out->timeMs = getU32(in + 4);
  out->state = static_cast<FlightState>(in[8]);
  out->flags = getU16(in + 9);
  out->altitudeM = getI16(in + 11) / 10.0f;
  out->velocityMps = getI16(in + 13) / 10.0f;
  out->accelG = getI16(in + 15) / 100.0f;
  out->batteryMv = getU16(in + 17);
  out->latitudeE7 = getI32(in + 19);
  out->longitudeE7 = getI32(in + 23);
  out->satellites = in[27];
  return DecodeResult::Ok;
}

uint16_t missedPackets(uint16_t previous, uint16_t current) {
  const uint16_t step = static_cast<uint16_t>(current - previous);
  return step == 0 ? 0 : static_cast<uint16_t>(step - 1);
}

size_t formatTelemetryLine(const TelemetryData& d, bool hasRadio, float rssiDbm, float snrDb,
                           char* out, size_t outSize) {
  char radio[32] = ",";
  if (hasRadio) {
    snprintf(radio, sizeof(radio), "%.1f,%.1f", static_cast<double>(rssiDbm),
             static_cast<double>(snrDb));
  }
  char gps[48] = ",";
  if (!(d.flags & kFlagGpsInvalid)) {
    snprintf(gps, sizeof(gps), "%.7f,%.7f", d.latitudeE7 / 1e7, d.longitudeE7 / 1e7);
  }
  const int n = snprintf(out, outSize, "TLM,%u,%u,%lu,%s,%.1f,%.1f,%.2f,%u,%u,%s,%u,%s",
                         static_cast<unsigned>(kPacketVersion), static_cast<unsigned>(d.sequence),
                         static_cast<unsigned long>(d.timeMs), flightStateName(d.state),
                         static_cast<double>(d.altitudeM), static_cast<double>(d.velocityMps),
                         static_cast<double>(d.accelG), static_cast<unsigned>(d.batteryMv),
                         static_cast<unsigned>(d.flags), gps,
                         static_cast<unsigned>(d.satellites), radio);
  return (n > 0 && static_cast<size_t>(n) < outSize) ? static_cast<size_t>(n) : 0;
}

}  // namespace avionics
