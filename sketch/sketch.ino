#define ARDUINO_USB_CDC_ON_BOOT 1
#define ARDUINO_USB_MODE 1
#define BOARD_HAS_PSRAM

#include <LittleFS.h>
#include <M5Unified.h>
#include <cmath>
#include <array>
#include <algorithm>
  
using std::array;
using std::sqrt;
using std::ceil;
using std::floor;

constexpr int pointCount = 100;
array<float, pointCount> xs{};
array<float, pointCount> ys{};
array<float, pointCount> sxs{};
array<float, pointCount> sys{};

float radius = 3.0f;
float bounceStrength = 0.8f;

int steps = 5;
float deltaTime = 0.0f;

float width = 0.0f;
float height = 0.0f; 

float GX = 0.0f;
float GY = 0.0f;
float GZ = 0.0f;

// --- Spatial Partitioning Grid Setup ---
// Assuming max screen size of 320x240 and min cell size of 6.0f (radius * 2):
// Max columns = 320 / 6 = 54, Max rows = 240 / 6 = 40. 
// 3000 cells is plenty of headroom for any standard M5Stack screen.
constexpr int MAX_GRID_CELLS = 3000; 
float cellSize = 6.0f;
int gridCols = 0;
int gridRows = 0;

array<int, MAX_GRID_CELLS> cellHead{};
array<int, pointCount> nextParticle{};

void updateGravity() {
  if (M5.Imu.update()) {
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

  // Initialize Grid Dimensions
  cellSize = radius * 2.0f;
  gridCols = static_cast<int>(ceil(width / cellSize));
  gridRows = static_cast<int>(ceil(height / cellSize));
  
  for (int i = 0; i < pointCount; i++) {
    float t = float(i) / (pointCount - 1);
    xs[i] = width * t;
    ys[i] = height * t;
  }
  
  deltaTime = 1.0f / steps;
}

void updateSimple() {
  for (int i = 0; i < pointCount; i++) {
    float* x = &xs[i];
    float* y = &ys[i];
    float* sx = &sxs[i];
    float* sy = &sys[i];
    
    *sx += GX * deltaTime;
    *sy += GY * deltaTime;

    *x += *sx * deltaTime;
    if (0.0f > *x - radius) {
      *x = radius; 
      *sx *= -bounceStrength;   
    }
    if (width < *x + radius) {
      *x = width - radius;
      *sx *= -bounceStrength;
    }
    
    *y += *sy * deltaTime;
    if (0.0f > *y - radius) {
      *y = radius;
      *sy *= -bounceStrength;
    }
    if (height < *y + radius) {
      *y = height - radius;
      *sy *= -bounceStrength;
    }
  }
}

// Helper function to resolve collision between particle i and j
inline void resolveCollision(int i, int j, float minDist, float minDistSq) {
  float diffX = xs[i] - xs[j];
  float diffY = ys[i] - ys[j];
  float distSq = (diffX * diffX) + (diffY * diffY);
  
  if (distSq < minDistSq && distSq > 0.0001f) {
    float dist = sqrt(distSq);
    float dx = diffX / dist;
    float dy = diffY / dist;
    float overlap = (minDist - dist) * 0.5f;
    
    xs[i] += dx * overlap;
    ys[i] += dy * overlap;
    xs[j] -= dx * overlap;
    ys[j] -= dy * overlap;
    
    sxs[i] += dx * overlap;
    sys[i] += dy * overlap;
    sxs[j] -= dx * overlap;
    sys[j] -= dy * overlap;     
  }
}

void updateCollide() {
  // 1. Clear the grid
  int totalCells = gridCols * gridRows;
  std::fill(cellHead.begin(), cellHead.begin() + totalCells, -1);

  // 2. Insert all particles into their respective grid cells
  for (int i = 0; i < pointCount; i++) {
    int col = static_cast<int>(xs[i] / cellSize);
    int row = static_cast<int>(ys[i] / cellSize);

    // Clamp to grid bounds just in case a particle sits right on the edge
    col = std::max(0, std::min(col, gridCols - 1));
    row = std::max(0, std::min(row, gridRows - 1));

    int cellIdx = row * gridCols + col;
    
    // Push particle to the front of this cell's linked list
    nextParticle[i] = cellHead[cellIdx];
    cellHead[cellIdx] = i;
  }

  // 3. Check collisions using the grid
  float minDist = radius * 2.0f;
  float minDistSq = minDist * minDist;

  for (int i = 0; i < pointCount; i++) {
    int col = static_cast<int>(xs[i] / cellSize);
    int row = static_cast<int>(ys[i] / cellSize);
    col = std::max(0, std::min(col, gridCols - 1));
    row = std::max(0, std::min(row, gridRows - 1));

    // Loop through the 3x3 neighborhood around particle i's cell
    for (int r = std::max(0, row - 1); r <= std::min(gridRows - 1, row + 1); r++) {
      for (int c = std::max(0, col - 1); c <= std::min(gridCols - 1, col + 1); c++) {
        int cellIdx = r * gridCols + c;
        int j = cellHead[cellIdx];

        // Walk the linked list of particles in this neighbor cell
        while (j != -1) {
          // Only check pairs once (i < j) to avoid duplicate collision math
          if (i < j) {
            resolveCollision(i, j, minDist, minDistSq);
          }
          j = nextParticle[j];
        }
      }
    }
  }
}

void loop() {
  M5.update();
  updateGravity();
  
  for (int i = 0; i < steps; i++) {
    updateSimple();
    updateCollide();
  }
  
  M5.Display.startWrite();
  M5.Display.clear();
  
  for (int i = 0; i < pointCount; i++) {
    M5.Display.fillCircle(xs[i], ys[i], radius, TFT_WHITE);
  }
  
  M5.Display.endWrite();
  
  delay(32);
}
