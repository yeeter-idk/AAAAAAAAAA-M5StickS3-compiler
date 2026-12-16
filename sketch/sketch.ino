#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <LittleFS.h>
#include <M5Unified.h>
 
float x = 0.0;
float y = 0.0;
float sx = 0.0;
float sy = 0.0;
float radius = 3.0;
float bounceStrength = 0.8;

float width = 0.0;
float height = 0.0;

float GX = 0.0;
float GY = 0.0;
float GZ = 0.0;

void updateGravity() {
  if(M5.Imu.update()){
    auto data = M5.Imu.getImuData();
    
    GX = -data.accel.x;
    GY = data.accel.y;
    GZ = data.accel.z;
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  width = M5.Display.width();
  height = M5.Display.height();
  
  x = width / 2.0;
  y = height / 2.0;
}

void loop() {
  M5.update();
  
  updateGravity();
  
  sx += GX;
  sy += GY;
  
  x += sx;
  if(0 > x - radius || width < x + radius){
    x -= sx;
    sx *= -bounceStrength;
  }
  y += sy;
  if(0 > y - radius || height < y + radius){
    y -= sy;
    sy *= -bounceStrength;
  }
  
  M5.Display.startWrite();
  M5.Display.clear();
  
  M5.Display.fillCircle(x, y, radius, TFT_WHITE);
  
  M5.Display.endWrite();
  
  delay(16);
}
