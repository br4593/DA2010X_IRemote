// Select one Arduino sketch for each PlatformIO build.
#if defined(DA2010X_EXAMPLE_ALL_COMMANDS)
#include "../../examples/AllCommands/AllCommands.ino"
#elif defined(DA2010X_EXAMPLE_SERIAL_CONTROL)
#include "../../examples/SerialControl/SerialControl.ino"
#elif defined(DA2010X_EXAMPLE_CUSTOM_CONFIGURATION)
#include "../../examples/CustomConfiguration/CustomConfiguration.ino"
#else
#include "../../examples/BasicControl/BasicControl.ino"
#endif
