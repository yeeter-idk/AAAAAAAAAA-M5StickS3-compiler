#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <LittleFS.h>
#include <M5Unified.h>
#include <esp_random.h>
#include <string>
#include <array>
#include <functional>

uint32_t rng_state;

inline float randf() {
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  return ((rng_state ^= rng_state << 5) >> 8) * 0x1.0p-24f;;
}

struct nameFuncPair {
  std::string name;
  std::function<void(float)> func;
};

M5Canvas canvas(&M5.Display);

int width;
int height;

float GX = 0.0f;
float GY = 0.0f;
float GZ = 0.0f;

float lastGX = 0.0f;
float lastGY = 0.0f;
float lastGZ = 0.0f;

unsigned long lastTime = 0;

struct {
  std::string state = "";
  
  float x;
  float y;
  float targetX;
  float targetY;
  
  float timer1 = 0.0f;
  float timer2 = 0.0f;
  float timer3 = 0.0f;
  
  // seconds 
  float FALL_ASLEEP_DURATION = 10.0f;
  float DIZZY_DURATION = 5.0f;
  float INACTIVITY_DURATION = 30.0f;
  float ANSWER_SHOW_DURATION = 3.0f;
  float ANSWER_PICK_DURATION = 3.0f;
  float EYE_WANDER_START = 5.0f;
  
  float TICKING_BOMB_DURATION = 60.0f;
  
  float EYE_SPEED = 6.0f;
  
  std::string ANSWER = "";
  
  std::array<char*, 8> ANSWER_LIST{
    "Yes",
    "Definitely",
    "Of course",
    "No",
    "Definitely not",
    "Not right now",
    "Hmm",
    "Maybe"   
  };
  
  float NAUSEA_LEVEL = 0.0f;
  float NAUSEA_THRESHOLD = 20.0f;
  float updateNauseaLevel(float deltaTime) {
    NAUSEA_LEVEL -= NAUSEA_LEVEL * deltaTime;
    
    float dx = GX - lastGX;
    float dy = GY - lastGY;
    float dz = GZ - lastGZ;
    
    return NAUSEA_LEVEL += sqrtf(dx * dx + dy * dy + dz * dz);
  }
  
  int actionIndex = 0;
  std::array<char*, 6> ACTION_LIST{
    "Magic 8 Ball", "question",
    "Rock Paper Scissors", "rockPaperScissors",
    "Bomb Prank ;)", "tickingBomb"
  };
 
  // logic
  // deltaTime is in seconds
  void logicNormal(float deltaTime) {
    timer1 -= deltaTime;
    if(timer1 <= -0.2f){
      timer1 = randf() * 2.0f + 3.0f;
    }
    
    timer2 -= deltaTime;
    if(timer2 <= 0.0f){
      changeState("fallAsleep");
      return;
    }
    
    timer3 -= deltaTime;
    if(timer3 <= 0.0f){
      targetX = randf() * 64.0f - 32.0f;
      targetY = randf() * 38.0f - 19.0f;
      timer3 = randf() * 4.0f + 2.0f;
    }
    
    x += (targetX - x) * deltaTime * EYE_SPEED;
    y += (targetY - y) * deltaTime * EYE_SPEED;
    
    if(NAUSEA_THRESHOLD < updateNauseaLevel(deltaTime)){
      changeState("dizzy");
      return;    
    }
    
    if(M5.BtnA.wasSingleClicked()){
      changeState(ACTION_LIST[actionIndex + 1]);
      return;
    }
    if(M5.BtnA.wasDoubleClicked()){
      actionIndex += 2;
      actionIndex = actionIndex % ACTION_LIST.size();
      return;
    }
    
    if(timer1 > 0.0f && NAUSEA_LEVEL < 7.0f){
      canvas.drawPngFile(LittleFS, "/open.png", x, y);
    }else{
      canvas.drawPngFile(LittleFS, "/close.png", x, y);    
    }
    
    if(M5.BtnA.isPressed()){
      canvas.setTextSize(1.5);
      canvas.setTextDatum(MC_DATUM);
      canvas.drawString(ACTION_LIST[actionIndex], width / 2.0f, height / 2.0f); 
    }
    
    if(M5.BtnB.isPressed()){
      stimulateWake();
      canvas.setCursor(0, 0);
      canvas.setTextSize(2.5);
      canvas.setTextDatum(TL_DATUM);
      canvas.printf(
        "%d%%\n%.3fv\n%s", 
        M5.Power.getBatteryLevel(), 
        M5.Power.getVBUSVoltage() / 1000.0, 
        M5.Power.isCharging() ? "Charging" : "Not charging"
      );
    }
  }
  void logicDizzy(float deltaTime) {
    timer1 -= deltaTime;    
    if(timer1 <= 0.0f){
      changeState("normal");
      return;    
    }
    
    if(NAUSEA_THRESHOLD < updateNauseaLevel(deltaTime)){
      timer1 = DIZZY_DURATION;
      NAUSEA_LEVEL = 0.0f;
    }    
    
    if(int(timer1 * 2.0f) % 2 == 0){
      canvas.drawPngFile(LittleFS, "/swirl_1.png", 0, 0);
    }else{
      canvas.drawPngFile(LittleFS, "/swirl_2.png", 0, 0);    
    }
  }
  
  void logicQuestion(float deltaTime) {
    timer1 -= deltaTime;    
    if(timer1 <= 0.0f){
      changeState("normal");
      return;
    }
    
    if(timer1 > ANSWER_SHOW_DURATION){ 
      ANSWER = ANSWER_LIST[(int)(randf() * ANSWER_LIST.size())];;
    } 
    
    canvas.setTextSize(2.7);
    canvas.setTextDatum(MC_DATUM);
    canvas.drawString(ANSWER.c_str(), width / 2.0f, height / 2.0f); 
  }
  
  void logicTickingBomb(float deltaTime) {
    float beepDistance = 1.0f; 
    if(timer1 <= 3.0f){
      beepDistance = 0.125f;  
    }else if(timer1 <= 5.0f){
      beepDistance = 0.25f;
    }else if(timer1 <= 10.0f){
      beepDistance = 0.5f;
    }
    
    if(timer1 > 0.0f && (timer1 - deltaTime) < 0.0f)
      M5.Speaker.tone(2500, 2000);
      
    timer1 -= deltaTime;    
    if(timer1 <= -2.0f || M5.BtnA.wasSingleClicked()){
      changeState("normal");
      return;
    }
    
    timer2 -= deltaTime;
    if(timer2 <= 0.0f && timer1 >= 0.0f){
      M5.Speaker.tone(2500, 60);
      timer2 += beepDistance;
    }
    
    if(timer1 > 0.0f){
      canvas.setTextSize(5.0f);
      canvas.setTextDatum(MC_DATUM);
      canvas.drawString(std::to_string(int(timer1) + 1).c_str(), width / 2.0f, height / 2.0f); 
    }
  }
  
  void logicRockPaperScissors(float deltaTime) {
    timer1 -= deltaTime;    
    if(timer1 <= 0.0f){
      changeState("normal");
      return;
    }
    
    if(timer1 < ANSWER_SHOW_DURATION){ 
      canvas.drawPngFile(LittleFS, ANSWER.c_str(), 0, 0);    
    }else{
      ANSWER = std::array<std::string, 3>{"/rock.png", "/paper.png", "/scissors.png"}[int(3.0 * randf())];
      canvas.setTextSize(3.5);
      canvas.setTextDatum(MC_DATUM);
      canvas.drawString(std::to_string(int(timer1 - ANSWER_PICK_DURATION) + 1).c_str(), width / 2.0f, height / 2.0f); 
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
      
      M5.update();
      while(M5.BtnA.isPressed()){
        delay(20);
        M5.update();
      }
      
      M5.Display.wakeup();
      M5.Display.setBrightness(100);
      
      canvas.fillSprite(0);
      canvas.drawPngFile(LittleFS, "/close.png", 0.0f, 0.0f);    
    
      M5.update();
      
      delay(500);
      
      M5.update();
      lastTime = millis();        

      changeState("normal");
      return;
    }
    
    if(NAUSEA_THRESHOLD < updateNauseaLevel(deltaTime)){
      changeState("dizzy");
      return;    
    }
    
    if(M5.BtnA.wasSingleClicked() || M5.BtnB.wasSingleClicked()){
      stimulateWake();
      return;
    }
    
    M5.Display.setBrightness((int)(timer1 / FALL_ASLEEP_DURATION * 100.0f));
    
    canvas.drawPngFile(LittleFS, "/close_sleep.png", 0, 0);     
  }
  
  void stimulateWake() {
    if("normal" == state){
      timer2 = INACTIVITY_DURATION;
      timer3 = EYE_WANDER_START;
      targetX = 0.0f;
      targetY = 0.0f;
    }
    if("fallAsleep" == state){
      changeState("normal");
    }
  }
  
  void changeState(std::string newState) {
    if("fallAsleep" == newState){
      timer1 = FALL_ASLEEP_DURATION;
    }else if("dizzy" == newState){
      M5.Display.setBrightness(100);
      timer1 = DIZZY_DURATION;
      NAUSEA_LEVEL = 0.0f;
    }else if("normal" == newState){
      M5.Display.setBrightness(100);
      timer1 = 0.0f;
      timer2 = INACTIVITY_DURATION;
      timer3 = EYE_WANDER_START;
      x = 0.0f;
      y = 0.0f;
      targetX = 0.0f;
      targetY = 0.0f;      
    }else if("question" == newState){
      timer1 = ANSWER_SHOW_DURATION + ANSWER_PICK_DURATION;
    }else if("rockPaperScissors" == newState){
      timer1 = ANSWER_SHOW_DURATION + ANSWER_PICK_DURATION;
    }else if("tickingBomb" == newState){
      timer1 = TICKING_BOMB_DURATION;
      timer2 = 0.0f;
    }
    
    state = newState;
    M5.update();
  }
  
  
  std::array<nameFuncPair, 6> STATE_FUNC_PAIR = {
    nameFuncPair{"normal", [this](float val) { this->logicNormal(val); }},
    nameFuncPair{"fallAsleep", [this](float val) { this->logicFallAsleep(val); }},
    nameFuncPair{"question", [this](float val) { this->logicQuestion(val); }},
    nameFuncPair{"rockPaperScissors", [this](float val) { this->logicRockPaperScissors(val); }},
    nameFuncPair{"dizzy", [this](float val) { this->logicDizzy(val); }},
    nameFuncPair{"tickingBomb", [this](float val) { this->logicTickingBomb(val); }}
  };
  
  // deltaTime is in seconds
  void update(float deltaTime) {
    for(nameFuncPair pair : STATE_FUNC_PAIR) if(pair.name == state) pair.func(deltaTime);
  } 
} Manager;

void updateGravity() {
  if(M5.Imu.update()){
    auto data = M5.Imu.getImuData();
    
    lastGX = GX;
    lastGY = GY;
    lastGZ = GZ;
    
    GX = -data.accel.x;
    GY = data.accel.y;
    GZ = data.accel.z;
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
  
  M5.Speaker.begin();
  M5.Speaker.setVolume(150); // 70
  
  M5.Display.setRotation(1);
  M5.Display.setBrightness(100);
  
  rng_state = esp_random();
  
  width = M5.Display.width();
  height = M5.Display.height();
  
  canvas.createSprite(width, height);
  canvas.setTextSize(2.5f);
  
  Manager.changeState("normal");
}

void loop() {
  M5.update();
  
  unsigned long newTime = millis();
  
  float deltaTime = (newTime - lastTime) / 1000.0f;
  
  if(deltaTime > 3.0f) deltaTime = 32.0f / 1000.0f;
  
  updateGravity();
  
  canvas.fillSprite(0);
  
  Manager.update(deltaTime);
   
  canvas.pushSprite(0, 0);
  
  lastTime = newTime;
  delay(32);
}
