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
  std::string state = "";
  
  float timer1 = 0.0f;
  float timer2 = 0.0f;
  
  // seconds
  float FALL_ASLEEP_DURATION = 5.0f;
  float DIZZY_DURATION = 5.0f;
  float INACTIVITY_DURATION = 8.0f; 
  
  // logic
  // deltaTime is in seconds
  void logicNormal(float deltaTime) {
    timer1 -= deltaTime;
    if(timer1 <= -0.1f){
      timer1 = randf() * 2.0f + 3.0f;
    }
    
    timer2 -= deltaTime;
    if(timer2 <= 0.0f){
      changeState("fallAsleep");
      return;
    }
    
    if(timer1 > 0.0f){
      canvas.drawPngFile(LittleFS, "/open.png", 0, 0);
    }else{
      canvas.drawPngFile(LittleFS, "/close.png", 0, 0);    
    }
  }
  void logicFallAsleep(float deltaTime) {
    timer1 -= deltaTime;
    if(timer1 <= 0.0f){  
      M5.Display.sleep();
      M5.Display.setBrightness(0);
        
      gpio_wakeup_enable(GPIO_NUM_11, GPIO_INTR_LOW_LEVEL);
      esp_sleep_enable_gpio_wakeup();
      
      esp_light_sleep_start(); // === sleeping here ===
      
      lastTime = millis();
        
      M5.Display.wakeup();
      M5.Display.setBrightness(100);
      
      changeState("normal");
      return;
    }
    
    M5.Display.setBrightness((int)(timer1 / FALL_ASLEEP_DURATION * 100.0f));
    
    canvas.drawPngFile(LittleFS, "/close_sleep.png", 0, 0);        
  }
  
  void changeState(std::string newState) {
    // transition code
    std::string transCode = state + ":" + newState;
    
    if("normal:fallAsleep" == transCode){
      timer1 = FALL_ASLEEP_DURATION;
    }else if("normal:dizzy" == transCode || "fallAsleep:dizzy" == transCode){
      M5.Display.setBrightness(100);
      timer1 = DIZZY_DURATION;
    }else if("fallAsleep:normal" == transCode || ":normal" == transCode){
      M5.Display.setBrightness(100);
      timer1 = 0;
      timer2 = INACTIVITY_DURATION;
    }
    
    state = newState;
    
    update(0.0f);
  }
  
  // deltaTime is in seconds
  void update(float deltaTime) {
    if("normal" == state) {
      logicNormal(deltaTime);
    }else if("fallAsleep" == state) {
      logicFallAsleep(deltaTime);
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
  
  Manager.changeState("normal");
  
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
