#include "daewoo_da2010x.h"

#include <stdint.h>

#include "da2010x_protocol.h"
#include "irremote_backend.h"
#include "transmission_backend.h"

namespace da2010x {

#if defined(ARDUINO)
DaewooDA2010X::DaewooDA2010X() : DaewooDA2010X(GetIrremoteBackend()) {}
#endif

DaewooDA2010X::DaewooDA2010X(TransmissionBackend& backend)
    : backend_(backend),
      config_(),
      tx_pin_(0),
      initialized_(false),
      last_error_(Error::kNone) {}

bool DaewooDA2010X::Begin(uint8_t tx_pin) {
  initialized_ = backend_.Initialize(tx_pin);
  if (initialized_) {
    tx_pin_ = tx_pin;
  }
  last_error_ = initialized_ ? Error::kNone : Error::kBackendFailure;
  return initialized_;
}

bool DaewooDA2010X::Send(Command command) {
  return Send(command, config_.frame_count);
}

bool DaewooDA2010X::Send(Command command, uint8_t frame_count) {
  if (!initialized_) {
    last_error_ = Error::kNotInitialized;
    return false;
  }
  if (!IsValidCommand(command)) {
    last_error_ = Error::kInvalidCommand;
    return false;
  }
  if (!IsValidFrameCount(frame_count)) {
    last_error_ = Error::kInvalidFrameCount;
    return false;
  }

  Waveform waveform;
  if (!GenerateWaveform(command, config_, waveform)) {
    last_error_ = Error::kInvalidConfiguration;
    return false;
  }

  switch (backend_.SendFrames(tx_pin_, waveform, config_.carrier_khz,
                              frame_count)) {
    case TransmissionResult::kCompleted:
      last_error_ = Error::kNone;
      return true;
    case TransmissionResult::kBackendFailure:
      last_error_ = Error::kBackendFailure;
      return false;
    case TransmissionResult::kTimingOverrun:
      last_error_ = Error::kTimingOverrun;
      return false;
  }
  return false;
}

bool DaewooDA2010X::Power() { return Send(Command::kPower); }

bool DaewooDA2010X::Rotation() { return Send(Command::kRotation); }

bool DaewooDA2010X::TempUp() { return Send(Command::kTempUp); }

bool DaewooDA2010X::TempDown() { return Send(Command::kTempDown); }

bool DaewooDA2010X::HeatLevel() { return Send(Command::kHeatLevel); }

bool DaewooDA2010X::Timer() { return Send(Command::kTimer); }

bool DaewooDA2010X::Animation() { return Send(Command::kAnimation); }

bool DaewooDA2010X::SetFrameCount(uint8_t frame_count) {
  ProtocolConfig config = config_;
  config.frame_count = frame_count;
  return SetConfiguration(config);
}

uint8_t DaewooDA2010X::GetFrameCount() const { return config_.frame_count; }

bool DaewooDA2010X::SetCarrierFrequency(uint8_t carrier_khz) {
  ProtocolConfig config = config_;
  config.carrier_khz = carrier_khz;
  return SetConfiguration(config);
}

uint8_t DaewooDA2010X::GetCarrierFrequency() const {
  return config_.carrier_khz;
}

bool DaewooDA2010X::SetConfiguration(const ProtocolConfig& config) {
  if (!IsValidFrameCount(config.frame_count)) {
    last_error_ = Error::kInvalidFrameCount;
    return false;
  }
  if (!IsValidConfiguration(config)) {
    last_error_ = Error::kInvalidConfiguration;
    return false;
  }

  config_ = config;
  last_error_ = Error::kNone;
  return true;
}

ProtocolConfig DaewooDA2010X::GetConfiguration() const { return config_; }

bool DaewooDA2010X::IsInitialized() const { return initialized_; }

Error DaewooDA2010X::GetLastError() const { return last_error_; }

}  // namespace da2010x
