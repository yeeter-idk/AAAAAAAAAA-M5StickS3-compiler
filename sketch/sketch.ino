#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <M5Unified.h>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
  
using std::array;
using std::vector;
using std::sqrt;
using std::pow;
using std::ceil;
using std::floor;
using std::clamp;

M5Canvas canvas(&M5.Display);

std::vector<std::vector<int>> GRID{};
int GRID_CELL_SIZE = 8;
int GRID_WIDTH;
int GRID_HEIGHT;
bool showGrid = true;

int pointCount = 250;
array<float, 250> xs{};
array<float, 250> ys{};
array<float, 250> sxs{};
array<float, 250> sys{};
float radius = 4.0;

float minDist = radius * 2.0f;
float minDistSqr = minDist * minDist;

float bounceStrength = 0.8;

int steps = 16;
float deltaTime = 0.0f;

float width = 0.0;
float height = 0.0; 

float GX = 0.0;
float GY = 0.0;
float GZ = 0.0;
float G = 3.0;

void logIndexGrid(int index) {
  // cell pos
  int cx = int(xs[index] / GRID_CELL_SIZE);
  int cy = int(ys[index] / GRID_CELL_SIZE);
  
  if(cx < 0 || cx >= GRID_WIDTH) return;
  if(cy < 0 || cy >= GRID_HEIGHT) return;
  
  GRID[cx + cy * GRID_WIDTH].push_back(index);
}

void updateGrid() {
  for(auto& cell : GRID){
    cell.clear();
  }
  
  for(int i = 0; i < pointCount; i++){
    logIndexGrid(i);
  }
}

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
  
  M5.Display.setBrightness(100);
  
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
  canvas.setPaletteColor(1, canvas.color565(14, 80, 204));
  canvas.setTextSize(2.5f);
  
  GRID_WIDTH = ceil(width / GRID_CELL_SIZE);
  GRID_HEIGHT = ceil(height / GRID_CELL_SIZE);
  
  GRID.resize(GRID_WIDTH * GRID_HEIGHT);
  for(int i = 0; i < GRID_WIDTH * GRID_HEIGHT; i++){
    GRID[i].reserve(10);
  }
  
  deltaTime = 1.0f / steps;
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

void collide(int i, int j) {
  if(i >= j) return;
  
  float* x = &xs[i];
  float* y = &ys[i];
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

void updateCollide() {
  for(int i = 0; i < pointCount; i++){   
    // center 
    int cx = int(xs[i] / GRID_CELL_SIZE);
    int cy = int(ys[i] / GRID_CELL_SIZE);
    
    for(int dx = -1; dx <= 1; dx++){
      for(int dy = -1; dy <= 1; dy++){
        int x = cx + dx;
        int y = cy + dy;
        
        if(x < 0 || x >= GRID_WIDTH) continue;
        if(y < 0 || y >= GRID_HEIGHT) continue;
        
        int cellIndex = x + y * GRID_WIDTH;
        
        for(int u = 0; u < GRID[cellIndex].size(); u++){
          collide(i, GRID[cellIndex][u]);
        }
      }
    }
  }
}

void loop() {
  M5.update();
  
  updateGravity();
  
  for(int i = 0; i < steps; i++){
    if(i % 2 == 0) updateGrid();
    updateSimple();
    updateCollide();
  }
 
  canvas.fillSprite(0);
  
  if(M5.BtnB.wasClicked()) showGrid = !showGrid;
  
  if(!showGrid){
    for(int i = 0; i < pointCount; i++){
      canvas.fillCircle(xs[i], ys[i], radius, 1);
    }
  }else{
    for(int y = 0; y < GRID_HEIGHT; y++){
      for(int x = 0; x < GRID_WIDTH; x++){
        bool drawCell = !GRID[x + y * GRID_WIDTH].empty();
        
        // fill alg
        if(!drawCell){
          int count = !GRID[clamp(x + 1, 0, GRID_WIDTH - 1) + y * GRID_WIDTH].empty();
          count += !GRID[clamp(x - 1, 0, GRID_WIDTH - 1) + y * GRID_WIDTH].empty();
          count += !GRID[x + clamp(y + 1, 0, GRID_HEIGHT - 1) * GRID_WIDTH].empty();
          count += !GRID[x + clamp(y - 1, 0, GRID_HEIGHT - 1) * GRID_WIDTH].empty();
          
          if(count >= 3) drawCell = true;
        }
        
        if(drawCell) canvas.fillRect(x * GRID_CELL_SIZE, y * GRID_CELL_SIZE, GRID_CELL_SIZE, GRID_CELL_SIZE, 1);
      }  
    }
  }
  
  if(M5.BtnA.isPressed()){
    canvas.setCursor(0, 0);
    canvas.printf("%d%%\n%.3fv", int(M5.Power.getBatteryLevel()), M5.Power.getVBUSVoltage() / 1000.0f);
  }
  
  canvas.pushSprite(0, 0);
  
  //delay(16);
}
