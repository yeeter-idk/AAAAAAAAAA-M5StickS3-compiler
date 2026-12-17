#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <esp_random.h>
#include <vector>

struct vec2 {
  int x;
  int y;
  
  void step(vec2 delta) {
    x += delta.x;
    y += delta.y;
  }
  
  bool operator==(const vec2&) const = default;
};

int SCALE = 5;
int WIDTH;
int HEIGHT;

uint32_t rng_state;

vec2 head;
int headDirection = 0;
int length = 10;
std::vector<vec2> body{};

vec2 apple;

int buttonBufferSize = 2;
std::vector<int> buttonBuffer{};
 
void updateSnake() {
  if(!body.empty()){
    body.erase(body.begin());
  }
  while(body.size() < length){
    body.push_back(head);
  }
  
  if(!buttonBuffer.empty()){
    headDirection += buttonBuffer.back();
    buttonBuffer.pop_back();
    headDirection = trueMod(headDirection, 4);
  }
  
  vec2 delta = dirToVec2(headDirection);
  
  head.step(delta);
  head.x = trueMod(head.x, WIDTH);
  head.y = trueMod(head.y, HEIGHT);
  
  if(head == apple){
    newApplePos();
    length++;
  }
}

void drawSnake() {
  // apple
  M5.Display.fillRect(apple.x * SCALE, apple.y * SCALE, SCALE, SCALE, TFT_WHITE);  
  
  // head 
  M5.Display.fillRect(head.x * SCALE, head.y * SCALE, SCALE, SCALE, TFT_WHITE);
  
  // body
  for(int i = 0; i < body.size(); i++){
    vec2 pos = body[i];
    M5.Display.fillRect(pos.x * SCALE, pos.y * SCALE, SCALE, SCALE, TFT_WHITE);
  }
}

void newApplePos() {
  vec2 testPos = vec2{randf() * WIDTH, randf() * HEIGHT};
  
  bool occupied = false;
  do{
    occupied = false;
    
    if(head == testPos){
      occupied = true;
    }else{
      for(int i = 0; i < body.size(); i++){
        if(body[i] == testPos){
          occupied = true;
          break;
        }
      }
    }
  }while(occupied);
  
  apple = testPos;
}

vec2 dirToVec2(int dir) {
  switch(dir) {
    case 0: return vec2{ 1,  0};
    case 1: return vec2{ 0,  1};
    case 2: return vec2{-1,  0};
    case 3: return vec2{ 0, -1};
  }
  
  return vec2{0, 0};
}

inline float randf() {
  rng_state ^= rng_state << 13;
  rng_state ^= rng_state >> 17;
  return ((rng_state ^= rng_state << 5) >> 8) * 0x1.0p-24f;;
}
  
int trueMod(int value, int base) {
  return ((value % base) + base) % base;
}
  
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  rng_state = esp_random();
  
  M5.Display.setRotation(1);
  
  WIDTH = M5.Display.width() / SCALE;
  HEIGHT = M5.Display.height() / SCALE;
  
  head = vec2{WIDTH / 2, HEIGHT / 2};
  
  newApplePos();
}

unsigned long lastTime = 0;
unsigned long FPS_INTERVAL = 120;

void loop() {
  M5.update();
  
  if(M5.BtnB.wasClicked()){
    buttonBuffer.push_back(-1);
  }
  if(M5.BtnA.wasClicked()){
    buttonBuffer.push_back(1);
  }
  if(buttonBuffer.size() > buttonBufferSize){
    buttonBuffer.erase(buttonBuffer.begin());
  }
  
  unsigned long curTime = millis();
  if(curTime - lastTime > FPS_INTERVAL){
    updateSnake();
  
    M5.Display.clear();
    drawSnake();
    
    lastTime = curTime;
  }
}
