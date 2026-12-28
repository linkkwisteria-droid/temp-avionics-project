#include "flight_state.h"

namespace avionics {

const char* flightStateName(FlightState state) {
  switch (state) {
    case FlightState::Boot: return "BOOT";
    case FlightState::SelfTest: return "SELF_TEST";
    case FlightState::Config: return "CONFIG";
    case FlightState::Pad: return "PAD";
    case FlightState::Boost: return "BOOST";
    case FlightState::Coast: return "COAST";
    case FlightState::Descent: return "DESCENT";
    case FlightState::Landed: return "LANDED";
  }
  return "UNKNOWN";
}

}  // namespace avionics
