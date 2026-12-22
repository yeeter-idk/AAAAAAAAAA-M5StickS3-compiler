#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <esp_random.h>
#include <vector>
#include <format>
  
M5Canvas canvas(&M5.Display);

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
int length = 0;
std::vector<vec2> body{};
bool gameover = false;

vec2 apple;

int buttonBufferSize = 2;
std::vector<int> buttonBuffer{};
 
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

void newApplePos() {
  vec2 testPos;
  
  bool occupied = false;
  do{
    testPos = vec2{int(randf() * WIDTH), int(randf() * HEIGHT)};
  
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

bool updateSnake() {
  if(!body.empty()){
    body.erase(body.begin());
  }
  while(body.size() < length){
    body.push_back(head);
  }
  
  if(!buttonBuffer.empty()){
    headDirection += buttonBuffer.front();
    buttonBuffer.erase(buttonBuffer.begin());
    headDirection = trueMod(headDirection, 4);
  }
  
  vec2 delta = dirToVec2(headDirection);
  
  head.step(delta);
  // wrap around 
  /*head.x = trueMod(head.x, WIDTH);
  head.y = trueMod(head.y, HEIGHT);*/
  
  if(head.x < 0 || head.x >= WIDTH) return true;
  if(head.y < 0 || head.y >= HEIGHT) return true;
  
  if(head == apple){
    newApplePos();
    length++;
  }else{
    for(int i = 0; i < body.size(); i++){
      if(head == body[i]) return true;
    }
  }
  
  return false;
}

void drawSnake() {
  // head 
  canvas.fillRect(head.x * SCALE, head.y * SCALE, SCALE, SCALE, 1);
  
  // body
  for(int i = 0; i < body.size(); i++){
    vec2 pos = body[i];
    canvas.fillRect(pos.x * SCALE, pos.y * SCALE, SCALE, SCALE, 1);
  }
}
  
void setup() {
  auto cfg = M5.config();
  M5.begin(cfg);
  
  rng_state = esp_random();
  
  M5.Display.setRotation(1);
  
  WIDTH = M5.Display.width() / SCALE;
  HEIGHT = M5.Display.height() / SCALE;
  
  canvas.setColorDepth(1);
  canvas.createSprite(WIDTH * SCALE, HEIGHT * SCALE);
  canvas.setPaletteColor(0, TFT_BLACK);
  canvas.setPaletteColor(1, TFT_WHITE);
  
  canvas.setTextDatum(TC_DATUM);
  canvas.setTextColor(1);
  
  head = vec2{WIDTH / 2, HEIGHT / 2};
  
  newApplePos();
}

unsigned long lastTime = 0;
unsigned long FPS_INTERVAL = 120;

void loop() {
  M5.update();
  
  if(gameover){
    if(M5.BtnA.wasClicked()){
      gameover = false;
    }
    return;
  }
  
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
    bool isDeath = updateSnake();
  
    canvas.clear();
    
    if(isDeath){
      gameover = true;
      
      head = vec2{WIDTH / 2, HEIGHT / 2};
      body.clear();
      
      canvas.setTextSize(3);
      canvas.drawString("Game over", WIDTH * SCALE * 0.5f, 20.0f);
      canvas.setTextSize(2);
      canvas.drawString(std::format("Score: {}", length).c_str(), WIDTH * SCALE * 0.5f, 70.0f);
      
      canvas.setTextSize(1);
      canvas.drawString("Press button to start over.", WIDTH * SCALE * 0.5f, 90.0f);
      
      length = 0;
      canvas.pushSprite(0, 0);
      delay(2000);
    }else{
      // draw apple
      canvas.fillRect(apple.x * SCALE, apple.y * SCALE, SCALE, SCALE, 1);  
    
      drawSnake();
      canvas.pushSprite(0, 0);
    }
    
    lastTime = curTime;
  }
}
