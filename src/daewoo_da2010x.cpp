#include "daewoo_da2010x.h"

#include <stdint.h>

#include "da2010x_protocol.h"
#include "irremote_backend.h"
#include "transmission_backend.h"

namespace da2010x {

#if defined(ARDUINO)
DaewooDA2010X::DaewooDA2010X() : DaewooDA2010X(GetIrremoteBackend()) {}
#endif

DaewooDA2010X::DaewooDA2010X(TransmissionBackend& objBackend)
    : m_objBackend(objBackend),
      m_stConfig(),
      m_u8TxPin(0),
      m_bInitialized(false),
      m_eLastError(Error::kNone) {}

bool DaewooDA2010X::Begin(uint8_t u8TxPin) {
  m_bInitialized = m_objBackend.Initialize(u8TxPin);
  if (m_bInitialized) {
    m_u8TxPin = u8TxPin;
  }
  m_eLastError = m_bInitialized ? Error::kNone : Error::kBackendFailure;
  return m_bInitialized;
}

bool DaewooDA2010X::Send(Command eCommand) {
  return Send(eCommand, m_stConfig.u8FrameCount);
}

bool DaewooDA2010X::Send(Command eCommand, uint8_t u8FrameCount) {
  if (!m_bInitialized) {
    m_eLastError = Error::kNotInitialized;
    return false;
  }
  if (!IsValidCommand(eCommand)) {
    m_eLastError = Error::kInvalidCommand;
    return false;
  }
  if (!IsValidFrameCount(u8FrameCount)) {
    m_eLastError = Error::kInvalidFrameCount;
    return false;
  }

  Waveform stWaveform;
  if (!GenerateWaveform(eCommand, m_stConfig, stWaveform)) {
    m_eLastError = Error::kInvalidConfiguration;
    return false;
  }

  switch (m_objBackend.SendFrames(m_u8TxPin, stWaveform,
                                  m_stConfig.u8CarrierKhz, u8FrameCount)) {
    case TransmissionResult::kCompleted:
      m_eLastError = Error::kNone;
      return true;
    case TransmissionResult::kBackendFailure:
      m_eLastError = Error::kBackendFailure;
      return false;
    case TransmissionResult::kTimingOverrun:
      m_eLastError = Error::kTimingOverrun;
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

bool DaewooDA2010X::SetFrameCount(uint8_t u8FrameCount) {
  ProtocolConfig stConfig = m_stConfig;
  stConfig.u8FrameCount = u8FrameCount;
  return SetConfiguration(stConfig);
}

uint8_t DaewooDA2010X::GetFrameCount() const { return m_stConfig.u8FrameCount; }

bool DaewooDA2010X::SetCarrierFrequency(uint8_t u8CarrierKhz) {
  ProtocolConfig stConfig = m_stConfig;
  stConfig.u8CarrierKhz = u8CarrierKhz;
  return SetConfiguration(stConfig);
}

uint8_t DaewooDA2010X::GetCarrierFrequency() const {
  return m_stConfig.u8CarrierKhz;
}

bool DaewooDA2010X::SetConfiguration(const ProtocolConfig& stConfig) {
  if (!IsValidFrameCount(stConfig.u8FrameCount)) {
    m_eLastError = Error::kInvalidFrameCount;
    return false;
  }
  if (!IsValidConfiguration(stConfig)) {
    m_eLastError = Error::kInvalidConfiguration;
    return false;
  }

  m_stConfig = stConfig;
  m_eLastError = Error::kNone;
  return true;
}

ProtocolConfig DaewooDA2010X::GetConfiguration() const { return m_stConfig; }

bool DaewooDA2010X::IsInitialized() const { return m_bInitialized; }

Error DaewooDA2010X::GetLastError() const { return m_eLastError; }

}  // namespace da2010x
