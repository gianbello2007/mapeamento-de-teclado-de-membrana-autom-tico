// Console serial duplo: escreve e le ao mesmo tempo pela USB nativa (Serial / HWCDC)
// e pela UART0 (Serial0, GPIO43/44 - porta "UART"/"COM" das DevKits com chip USB-serial).
// Assim os comandos L/P/R/T funcionam em qualquer uma das duas portas USB da placa.
#pragma once
#include <Arduino.h>

class DualSerial : public Stream {
public:
  void begin(unsigned long baud) {
    Serial.begin(baud);
#if ARDUINO_USB_CDC_ON_BOOT
    Serial.setTxTimeoutMs(0);          // nao trava se a USB nativa nao estiver aberta
    Serial0.begin(baud);
#endif
  }
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t* b, size_t n) override {
    Serial.write(b, n);
#if ARDUINO_USB_CDC_ON_BOOT
    Serial0.write(b, n);
#endif
    return n;
  }
  int available() override {
#if ARDUINO_USB_CDC_ON_BOOT
    return Serial.available() + Serial0.available();
#else
    return Serial.available();
#endif
  }
  int read() override {
    if (Serial.available()) return Serial.read();
#if ARDUINO_USB_CDC_ON_BOOT
    if (Serial0.available()) return Serial0.read();
#endif
    return -1;
  }
  int peek() override {
    if (Serial.available()) return Serial.peek();
#if ARDUINO_USB_CDC_ON_BOOT
    if (Serial0.available()) return Serial0.peek();
#endif
    return -1;
  }
  void flush() override {
    Serial.flush();
#if ARDUINO_USB_CDC_ON_BOOT
    Serial0.flush();
#endif
  }
};

extern DualSerial Con;
