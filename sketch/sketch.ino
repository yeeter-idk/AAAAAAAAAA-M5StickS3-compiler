#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <string>
  
using std::to_string;
using std::format;
  
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  M5.Display.setTextSize(3);
  
  M5.Display.setRotation(1);
}

void loop() {
  M5.update();
  
  M5.Display.clear();
  M5.Display.setCursor(0, 0);
  M5.Display.printf(
    "%d%%\nVoltage: %dv\n%s", 
    M5.Power.getBatteryLevel(),
    M5.Power.getBatteryVoltage(),
    M5.Power.isCharging() ? format("Charging: {}v", M5.Power.getVBUSVoltage()) : "Not Charging"
  );
  
  delay(2000);
}
