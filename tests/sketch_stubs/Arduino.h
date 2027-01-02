#ifndef DA2010X_TESTS_SKETCH_STUBS_ARDUINO_H_
#define DA2010X_TESTS_SKETCH_STUBS_ARDUINO_H_

#include <stdint.h>

#include <string>

#define F(text) text

/// Supplies scripted input and discards output.
class FakeSerial {
 public:
  void begin(uint32_t) {}
  int available() const { return static_cast<int>(strInput.size()); }
  int read() {
    if (strInput.empty()) {
      return -1;
    }
    const char cNext = strInput.front();
    strInput.erase(0, 1);
    return static_cast<unsigned char>(cNext);
  }
  template <typename T>
  void print(const T&) {}
  template <typename T>
  void println(const T&) {}

  std::string strInput;
};

extern FakeSerial Serial;

#endif  // DA2010X_TESTS_SKETCH_STUBS_ARDUINO_H_
