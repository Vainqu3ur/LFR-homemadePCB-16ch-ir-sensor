/*
 * PART 1 V7: Calibration Tool with SD File Management
 * Hardware: Arduino Micro, OLED, SD (Pin 12), Buttons (4, 10, A5)
 * Function: Calibrate (Save) OR Delete File
 */

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <SD.h>

// ================= PIN DEFINITIONS =================
#define MUX_SIG A0
#define MUX_S0 A4
#define MUX_S1 A3
#define MUX_S2 A2
#define MUX_S3 A1

// BUTTONS
#define BTN_TOP   4    // Select / Confirm / Start Calib
#define BTN_RIGHT 10   // Go to Delete Menu
#define BTN_LEFT  A5   // Cancel / Back

// SD CARD
#define SD_CS_PIN 12   
#define FILENAME "CALIB.TXT"

// OLED
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// ================= VARIABLES =================
int sensorRaw[16];        
int finalThresholds[16]; 
bool sdAvailable = false;

const int muxChannel[16][4] = {
  {0,0,0,0}, {1,0,0,0}, {0,1,0,0}, {1,1,0,0}, {0,0,1,0}, {1,0,1,0}, {0,1,1,0}, {1,1,1,0}, 
  {0,0,0,1}, {1,0,0,1}, {0,1,0,1}, {1,1,0,1}, {0,0,1,1}, {1,0,1,1}, {0,1,1,1}, {1,1,1,1}  
};

void setup() {
  // PINS
  pinMode(MUX_S0, OUTPUT); pinMode(MUX_S1, OUTPUT);
  pinMode(MUX_S2, OUTPUT); pinMode(MUX_S3, OUTPUT);
  pinMode(BTN_TOP, INPUT_PULLUP);
  pinMode(BTN_RIGHT, INPUT_PULLUP);
  pinMode(BTN_LEFT, INPUT_PULLUP);

  Serial.begin(9600);

  // OLED
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) for(;;); 
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setTextSize(1);
  
  // SD INIT
  display.setCursor(0,0);
  display.println("CHECKING SD...");
  display.display();
  delay(500);

  if (!SD.begin(SD_CS_PIN)) {
    display.println("SD FAIL (Pin 12)!");
    sdAvailable = false;
  } else {
    display.println("SD OK!");
    sdAvailable = true;
  }
  display.display();
  delay(1000);

  showMainMenu();
}

void loop() {
  // --- MAIN MENU LOGIC ---
  
  // 1. TOP BUTTON: Start Calibration
  if (digitalRead(BTN_TOP) == LOW) {
    runIndividualCalibration();
    showMainMenu(); // Return to menu after done
  }

  // 2. RIGHT BUTTON: Go to Delete Menu
  if (digitalRead(BTN_RIGHT) == LOW) {
    deleteFileMenu();
    showMainMenu(); // Return to menu after done
  }
}

// ================= DELETE FUNCTIONALITY =================

void deleteFileMenu() {
  delay(300); // Debounce
  
  // Step 1: Check if file exists
  if (!sdAvailable) {
    showMessage("NO SD CARD", "Cannot Delete.");
    return;
  }
  
  if (!SD.exists(FILENAME)) {
    showMessage("FILE NOT FOUND", "Nothing to del.");
    return;
  }

  // Step 2: Confirmation Screen
  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(2);
  display.println("DELETE?");
  display.setTextSize(1);
  display.setCursor(0, 30);
  display.println("File: CALIB.TXT");
  display.println("");
  display.println("TOP  = YES (Nuke it)");
  display.println("LEFT = NO  (Cancel)");
  display.display();

  // Step 3: Wait for user decision
  while(true) {
    // CONFIRM DELETE
    if (digitalRead(BTN_TOP) == LOW) {
      display.clearDisplay();
      display.setCursor(0,0);
      display.println("DELETING...");
      display.display();
      
      SD.remove(FILENAME); // <--- THE DELETE COMMAND
      delay(1000);
      
      if (!SD.exists(FILENAME)) {
        showMessage("SUCCESS!", "File Deleted.");
      } else {
        showMessage("ERROR!", "Delete Failed.");
      }
      return;
    }

    // CANCEL
    if (digitalRead(BTN_LEFT) == LOW) {
      showMessage("CANCELLED", "File Safe.");
      return;
    }
  }
}

// ================= HELPER UI =================

void showMainMenu() {
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0,0);
  display.println("--- MAIN MENU ---");
  display.println("");
  
  display.println("TOP   : Calibrate");
  display.println("RIGHT : Delete File");
  
  display.setCursor(0, 50);
  if (sdAvailable) {
    if (SD.exists(FILENAME)) display.print("Status: File Exists");
    else display.print("Status: No File");
  } else {
    display.print("Status: No SD");
  }
  
  display.display();
  delay(500); // Prevent accidental double press
}

void showMessage(String title, String sub) {
  display.clearDisplay();
  display.setCursor(0,0);
  display.setTextSize(2);
  display.println(title);
  display.setTextSize(1);
  display.println(sub);
  display.display();
  delay(2000);
}

// ================= CALIBRATION LOGIC (V5) =================

int readSensorSmoothed(int channel) {
  long total = 0;
  digitalWrite(MUX_S0, muxChannel[channel][0]);
  digitalWrite(MUX_S1, muxChannel[channel][1]);
  digitalWrite(MUX_S2, muxChannel[channel][2]);
  digitalWrite(MUX_S3, muxChannel[channel][3]);
  for(int k=0; k<5; k++) { total += analogRead(MUX_SIG); delayMicroseconds(20); }
  return total / 5;
}

void runIndividualCalibration() {
  long sumMin[16]; long sumMax[16];
  for(int i=0; i<16; i++) { sumMin[i]=0; sumMax[i]=0; }

  for (int round = 1; round <= 3; round++) {
    int tempMin[16]; int tempMax[16];
    for(int i=0; i<16; i++) { tempMin[i]=1023; tempMax[i]=0; }

    display.clearDisplay(); display.setCursor(0,0);
    display.setTextSize(2); display.print("ROUND "); display.print(round); display.println("/3");
    display.setTextSize(1); display.println("Scan (7s)..."); display.display();
    delay(500); 

    long startTime = millis();
    while(millis() - startTime < 7000) { 
      // Allow Cancel with Left Button
      if (digitalRead(BTN_LEFT) == LOW) return;
      
      for (int i = 0; i < 16; i++) {
        int actual = 15 - i; int val = readSensorSmoothed(i); 
        if(val > tempMax[actual]) tempMax[actual] = val;
        if(val < tempMin[actual]) tempMin[actual] = val;
      }
    }
    for(int i=0; i<16; i++) { sumMin[i] += tempMin[i]; sumMax[i] += tempMax[i]; }
    display.clearDisplay(); display.setCursor(0,0); display.println("Rest..."); display.display(); delay(1000); 
  }

  // CALC & SAVE
  if (sdAvailable) {
    if (SD.exists(FILENAME)) SD.remove(FILENAME); // Overwrite old
    File dataFile = SD.open(FILENAME, FILE_WRITE);
    
    if (dataFile) {
       for(int i=0; i<16; i++) {
        long avgMin = sumMin[i] / 3; long avgMax = sumMax[i] / 3;
        long range = avgMax - avgMin;
        finalThresholds[i] = avgMin + (range * 0.30);
        dataFile.println(finalThresholds[i]);
      }
      dataFile.close();
      showMessage("SAVED!", "To CALIB.TXT");
    } else {
      showMessage("ERROR", "Write Failed");
    }
  } else {
    showMessage("NO SD", "Data not saved");
  }
}