#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <LittleFS.h>
#include <M5Unified.h>
#include <esp_random.h>
#include <string>

uint32_t rng_state;

inline float randf() {
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  return ((rng_state ^= rng_state << 5) >> 8) * 0x1.0p-24f;;
}

M5Canvas canvas(&M5.Display);

unsigned long lastTime = 0;

struct {
  std::string state = "normal";
  
  float timer = 0.0f;
  
  // seconds
  float FALL_ASLEEP_DURATION = 5.0f;
  float DIZZY_DURATION = 5.0f;
  
  // logic
  // deltaTime is in seconds
  void logicNormal(float deltaTime) {
    timer -= deltaTime;
    if(timer <= -0.1f){
      timer = randf() * 2.0f + 3.0f;
    }
    
    if(timer > 0.0f){
      canvas.drawPngFile(LittleFS, "/open.png", 0, 0);
    }else{
      canvas.drawPngFile(LittleFS, "/close.png", 0, 0);    
    }
  }
  
  void changeState(std::string newState) {
    // transition code
    std::string transCode = state + ":" + newState;
    
    if("normal:fallAsleep" == transCode){
      timer = FALL_ASLEEP_DURATION;
    }else if("normal:dizzy" == transCode || "fallAsleep:dizzy" == transCode){
      timer = DIZZY_DURATION;
    }else if("fallAsleep:normal" == transCode){
      timer = 0;
    }
    
    state = newState;
  }
  
  // deltaTime is in seconds
  void update(float deltaTime) {
    if("normal" == state) {
      logicNormal(deltaTime);
    }
  } 
} Manager;

float GX = 0.0;
float GY = 0.0;
float GZ = 0.0;
float G = 3.0;

void updateGravity() {
  if(M5.Imu.update()){
    auto data = M5.Imu.getImuData();
    
    GX = -data.accel.x * G;
    GY = data.accel.y * G;
    GZ = data.accel.z * G;
  }
}

void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  pinMode(46, OUTPUT);
  digitalWrite(46, LOW);
  
  if(!LittleFS.begin(true)){
    M5.Display.print("Fail 1");
  }
  if(!LittleFS.exists("/open.png")){
    M5.Display.print("Fail 2");
  }
  
  M5.Display.setRotation(1);
  M5.Display.setBrightness(100);
  
  rng_state = esp_random();
  
  int width = M5.Display.width();
  int height = M5.Display.height();
  
  canvas.createSprite(width, height);
  canvas.setTextSize(2.5f);
}

void loop() {
  M5.update();
  
  unsigned long newTime = millis();
  
  float deltaTime = (newTime - lastTime) / 1000.0f;
  
  updateGravity();
  
  canvas.fillSprite(0);
  
  Manager.update(deltaTime);
   
  canvas.pushSprite(0, 0);
  
  lastTime = newTime;
  delay(32);
}
