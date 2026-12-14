#ifndef DA2010X_SRC_IRREMOTE_BACKEND_H_
#define DA2010X_SRC_IRREMOTE_BACKEND_H_

#if defined(ARDUINO)
#include "transmission_backend.h"

namespace da2010x {

/// Returns the shared Arduino-IRremote backend. Arduino builds only.
TransmissionBackend& GetIrremoteBackend();

}  // namespace da2010x
#endif  // defined(ARDUINO)

#endif  // DA2010X_SRC_IRREMOTE_BACKEND_H_
