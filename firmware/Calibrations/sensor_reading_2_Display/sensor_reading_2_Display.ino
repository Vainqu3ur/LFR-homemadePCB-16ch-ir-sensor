#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// --- HARDWARE CONFIGURATION ---
// Multiplexer Pins (Using Analog pins as Digital Outputs on Micro)
#define MUX_S0 A4
#define MUX_S1 A3
#define MUX_S2 A2
#define MUX_S3 A1
#define MUX_SIG A0

// OLED Display Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// --- VISUAL SETTINGS ---
const int BOX_W = 10;
const int BOX_H = 14;

// Coordinate Mapping "Winged Arch"
// 0-7 are Right Side, 8-15 are Left Side
const int sensX[16] = {
  118, 106, 115, 112, // 0(Base), 1(Inner), 2(MidOut), 3(TopOut) -- Swapped 2 & 3
  104, 92, 80, 67,    // 4, 5, 6, 7 (Moved 7 Left 1px: 68 -> 67)
  51, 38, 26, 14,     // 8, 9, 10, 11 (Moved 8 Right 1px: 50 -> 51)
  6,  3,  12, 0       // 12(TopOut), 13(MidOut), 14(Inner), 15(Base)
};

const int sensY[16] = {
  50, 50, 34, 18,      // 0, 1, 2(Stack Mid), 3(Stack Top) -- Swapped 2 & 3
  2,  1,  0,  0,       // 4, 5, 6, 7
  0,  0,  1,  2,       // 8, 9, 10, 11
  18, 34, 50, 50       // 12(Stack Top), 13(Stack Mid), 14, 15
};

// Storage for sensor values
int sensorValues[16];

void setup() {
  // 1. Initialize Mux Pins
  pinMode(MUX_S0, OUTPUT);
  pinMode(MUX_S1, OUTPUT);
  pinMode(MUX_S2, OUTPUT);
  pinMode(MUX_S3, OUTPUT);
  pinMode(MUX_SIG, INPUT);

  // 2. Initialize OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { 
    for(;;); // Loop forever if display fails
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  display.display();
}

void loop() {
  // --- STEP 1: READ SENSORS ---
  for (int i = 0; i < 16; i++) {
    int val = readMux(i);
    
    // --- MIRROR FIX ---
    // Changed from "15 - i" to just "i".
    // This flips the mapping. Now Mux 0 goes to Box 0 (Right), 
    // instead of Box 15 (Left).
    sensorValues[i] = val; 
  }

  // --- STEP 2: DRAW TO OLED ---
  display.clearDisplay();
  
  for (int i = 0; i < 16; i++) {
    drawSensor(i, sensorValues[i]);
  }

  display.display();
}

// Function to control Mux pins and read value
int readMux(int channel) {
  digitalWrite(MUX_S0, bitRead(channel, 0));
  digitalWrite(MUX_S1, bitRead(channel, 1));
  digitalWrite(MUX_S2, bitRead(channel, 2));
  digitalWrite(MUX_S3, bitRead(channel, 3));
  
  delayMicroseconds(10); 
  return analogRead(MUX_SIG);
}

void drawSensor(int id, int value) {
  int x = sensX[id];
  int y = sensY[id];

  // If value > 500 (Black line found), fill the box
  if (value > 500) {
    display.fillRect(x, y, BOX_W, BOX_H, WHITE);
    display.setTextColor(BLACK); // Black text on white fill
  } else {
    display.drawRect(x, y, BOX_W, BOX_H, WHITE);
    display.setTextColor(WHITE); // White text on black background
  }

  // Draw the ID number inside the box
  // Adjust cursor to center the number
  if(id < 10) {
    display.setCursor(x + 3, y + 3);
  } else {
    display.setCursor(x - 1, y + 3); // Squeeze double digits (10-15) slightly left
  } 
  display.print(id);
}