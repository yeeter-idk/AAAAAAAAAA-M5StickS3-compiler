#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <vector>

struct vec2 {
  int x;
  int y;
  
  void step(vec2 delta) {
    x += delta.x;
    y += delta.y;
  }
};

int SCALE = 5;
int WIDTH;
int HEIGHT;

vec2 head;
int headDirection = 0;
int length = 10;
std::vector<vec2> body{};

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
}

void drawSnake() {
  // head 
  M5.Display.fillRect(head.x * SCALE, head.y * SCALE, SCALE, SCALE, TFT_WHITE);
  
  // body
  for(int i = 0; i < body.size(); i++){
    vec2 pos = body[i];
    M5.Display.fillRect(pos.x * SCALE, pos.y * SCALE, SCALE, SCALE, TFT_WHITE);
  }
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
  
int trueMod(int value, int base) {
  return ((value % base) + base) % base;
}
  
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  M5.Display.setRotation(1);
  
  WIDTH = M5.Display.width() / SCALE;
  HEIGHT = M5.Display.height() / SCALE;
  
  head = vec2{WIDTH / 2, HEIGHT / 2};
}

unsigned long lastTime = 0;
unsigned long FPS_INTERVAL = 150;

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
