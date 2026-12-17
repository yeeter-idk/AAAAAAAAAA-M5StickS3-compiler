#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <format>
#include <string>
  
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  M5.Display.setTextSize(2);
  
  M5.Display.setRotation(1);
}

void loop() {
  M5.update();
  
  M5.Display.clear();
  M5.Display.setCursor(0, 0);
  
  std::string status = M5.Power.isCharging() 
    ? std::format("Charging: {:.3f}v", M5.Power.getVBUSVoltage() / 1000.0f) 
    : "Not Charging";
  
  M5.Display.print(std::format(
    "{}%\nVoltage: {:.3f}v\n{}", 
    M5.Power.getBatteryLevel(),
    M5.Power.getBatteryVoltage() / 1000.0f,
    status    
  ).c_str());
  
  delay(2000);
}
