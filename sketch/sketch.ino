#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <LittleFS.h>
#include <M5Unified.h>
#include <cmath>
#include <array>
  
using std::array;
using std::sqrt;
using std::pow;
using std::ceil;
using std::floor;

M5Canvas canvas(&M5.Display);

int pointCount = 100;
array<float, 100> xs{};
array<float, 100> ys{};
array<float, 100> sxs{};
array<float, 100> sys{};
float radius = 4.0;
float bounceStrength = 0.8;

int steps = 4;
float deltaTime = 0.0f;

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
  
  for(int i = 0; i < pointCount; i++){
    float t = float(i) / (pointCount - 1);
    xs[i] = width * t;
    ys[i] = height * t;
  }
  
  canvas.setColorDepth(1);
  canvas.createSprite(width, height);
  canvas.setPaletteColor(0, TFT_BLACK);
  canvas.setPaletteColor(1, canvas.color565(60, 100, 255));
  canvas.setTextSize(2.5f);
  
  deltaTime = 1.0 / steps;
}

void updateSimple() {
  for(int i = 0; i < pointCount; i++){
    float* x = &xs[i];
    float* y = &ys[i];
    float* sx = &sxs[i];
    float* sy = &sys[i];
    
    *sx += GX * deltaTime;
    *sy += GY * deltaTime;

    *x += *sx * deltaTime;
    if(0.0f > *x - radius){
      *x = radius; 
      *sx *= -bounceStrength;   
    }
    if(width < *x + radius){
      *x = width - radius;
      *sx *= -bounceStrength;
    }
    
    *y += *sy * deltaTime;
    if(0.0f > *y - radius){
      *y = radius;
      *sy *= -bounceStrength;
    }
    if(height < *y + radius){
      *y = height - radius;
      *sy *= -bounceStrength;
    }
  }
}

void updateCollide() {
  float minDist = radius * 2.0f;
  float minDistSqr = minDist * minDist;
  for(int i = 0; i < pointCount; i++){
    float* x = &xs[i];
    float* y = &ys[i];
    
    for(int j = i + 1; j < pointCount; j++){
      float* ox = &xs[j];
      float* oy = &ys[j];
      
      float diffX = *x - *ox;
      float diffY = *y - *oy;
      
      float dist = (diffX * diffX) + (diffY * diffY);
      
      if(dist < minDistSqr){
        dist = sqrt(dist);
        
        if(dist < 0.01f) dist = 0.1f;
        
        float dx = diffX / dist;
        float dy = diffY / dist;
        
        float overlap = (minDist - dist) / 2.0f;
        
        *x += dx * overlap;
        *y += dy * overlap;
        *ox -= dx * overlap;
        *oy -= dy * overlap;
        
        sxs[i] += dx * overlap;
        sys[i] += dy * overlap;
        sxs[j] -= dx * overlap;
        sys[j] -= dy * overlap;     
      }
    }
  }
}

void loop() {
  M5.update();
  
  updateGravity();
  
  for(int i = 0; i < steps; i++){
    updateSimple();
    updateCollide();
  }
 
  canvas.fillSprite(0);
  
  for(int i = 0; i < pointCount; i++){
    canvas.fillCircle(xs[i], ys[i], radius, 1);
  }
  
  if(M5.BtnA.isHolding()){
    canvas.setCursor(0, 0);
    canvas.printf("%d%%\n%.3fv", int(M5.Power.getBatteryLevel()), M5.Power.getVBUSVoltage() / 1000.0f);
  }
  canvas.pushSprite(0, 0);
  
  //delay(16);
}
