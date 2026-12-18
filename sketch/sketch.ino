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
      timer = randf() * 5.0f + 2.0f;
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
  
  M5.Display.setBrightness(100);
  
  rng_state = esp_random();
  
  int width = M5.Display.width();
  int height = M5.Display.height();
  
  //canvas.setColorDepth(1);
  canvas.createSprite(width, height);
  //canvas.setPaletteColor(0, TFT_BLACK);
  //canvas.setPaletteColor(1, TFT_WHITE);
  canvas.setTextSize(2.5f);
}

void loop() {
  M5.update();
  
  //return;
  
  updateGravity();
  
  canvas.fillSprite(0);
  
  Manager.update(32.0f / 1000.0f);
   
  canvas.pushSprite(0, 0);
  
  delay(32);
}
