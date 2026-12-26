/*
 * MASTER LINE FOLLOWER - v50 (Finish Line Logic)
 * Hardware: Arduino Micro, TB6612FNG, Mux, 16 Sensors, OLED, Buzzer
 * Update: Stops the robot if ALL sensors detect a line (Finish Line), 
 * but ONLY if we are in Normal (White Background) mode.
 */

#include <Wire.h>
#include <EEPROM.h>
#include "SSD1306Ascii.h"
#include "SSD1306AsciiWire.h"

#define PWMA 5   
#define AIN1 8   
#define AIN2 7   
#define PWMB 9   
#define BIN1 6   
#define BIN2 11  
#define STBY 13  
#define MUX_SIG A0
#define MUX_S0 A4
#define MUX_S1 A3
#define MUX_S2 A2
#define MUX_S3 A1
#define BTN_TOP 4
#define BTN_RIGHT 10
#define BTN_LEFT A5
#define BUZZER_PIN 17 

SSD1306AsciiWire oled;

// ================= TUNING =================
float Kp = 0.41;
float Kd = 0.50;

// SPEED
int leftBaseSpeed = 240; 
int rightBaseSpeed = 255; 
int maxSpeed = 255;
int turnSpeed = 200; 

int turnSpeedLeft = 140;  
int turnSpeedRight = 140; 

int autoCalibSpeed = 100; 

// VARS
int liveL = 0, liveR = 0;
int sensorRaw[16], finalThresholds[16], binaryState[16], sensorValue[16]; 
long positionVal = 0; 
float lastError = 0;

enum State {MENU, VIEW_GRID, DEL_CALIB, DEL_PID, CONFIRM_START, RUNNING, CALIBRATING, FINISHED};
State currentState = MENU;

bool dataSaved = false;
String currentJunction = "-";
unsigned long lastDisplayTime = 0;

bool isWhiteLineMode = false; 
bool invertedMode = false;    
unsigned long lineLostTime = 0;

const int muxChannel[16][4]={{0,0,0,0},{1,0,0,0},{0,1,0,0},{1,1,0,0},{0,0,1,0},{1,0,1,0},{0,1,1,0},{1,1,1,0},{0,0,0,1},{1,0,0,1},{0,1,0,1},{1,1,0,1},{0,0,1,1},{1,0,1,1},{0,1,1,1},{1,1,1,1}};
const int displayMap[14]={0,2,3,4,5,6,7,8,9,10,11,12,13,15};

// EEPROM MAP
#define ADDR_THRESH 0   
#define ADDR_KP     40  
#define ADDR_KD     44  
#define ADDR_L_SPD  60  
#define ADDR_R_SPD  62  
#define ADDR_M_SPD  64  

#define ADDR_FLAG_CAL 50 
#define ADDR_FLAG_SET 51 
#define MAGIC_ID      124 

void setup() {
  pinMode(PWMA,OUTPUT); pinMode(AIN1,OUTPUT); pinMode(AIN2,OUTPUT);
  pinMode(PWMB,OUTPUT); pinMode(BIN1,OUTPUT); pinMode(BIN2,OUTPUT);
  pinMode(STBY,OUTPUT); digitalWrite(STBY,LOW);
  pinMode(MUX_S0,OUTPUT); pinMode(MUX_S1,OUTPUT); pinMode(MUX_S2,OUTPUT); pinMode(MUX_S3,OUTPUT);
  pinMode(BTN_TOP,INPUT_PULLUP); pinMode(BTN_RIGHT,INPUT_PULLUP); pinMode(BTN_LEFT,INPUT_PULLUP);
  pinMode(BUZZER_PIN,OUTPUT); 
  Serial1.begin(9600); 

  Wire.begin(); Wire.setClock(400000L);
  oled.begin(&Adafruit128x64, 0x3C); oled.setFont(Adafruit5x7); oled.clear();
  oled.println(F("BOOT v50..."));
  
  loadData(); 
  
  delay(1000); drawMenu(); beepBlocking(100); 
}

void loop() {
  switch(currentState) {
    case MENU: handleMenu(); break;
    case VIEW_GRID: handleViewGrid(); break; 
    case DEL_CALIB: handleDeleteCalib(); break;   
    case DEL_PID:   handleDeletePID(); break; 
    case CONFIRM_START: handleConfirm(); break;
    case RUNNING: runRobot(); break;
    case CALIBRATING: runCalibration(); break;
    case FINISHED: handleFinished(); break; // New State
  }
}

void beep(int f, int d) {
  if(f<=0)return; long us=1000000/f/2; long l=(long)d*1000/(us*2);
  for(long i=0;i<l;i++){ digitalWrite(BUZZER_PIN,HIGH); delayMicroseconds(us); digitalWrite(BUZZER_PIN,LOW); delayMicroseconds(us); }
}
void click(){ beepBlocking(20); } 
void startSnd(){ beepBlocking(100); delay(50); beepBlocking(200); } 
void stopSnd(){ beepBlocking(200); delay(50); beepBlocking(50); }
void beepBlocking(int duration) {
  unsigned long start = millis();
  while(millis() - start < duration) {
    digitalWrite(BUZZER_PIN, HIGH); delayMicroseconds(500);
    digitalWrite(BUZZER_PIN, LOW); delayMicroseconds(500);
  }
}

// ================= DATA =================
void loadData() {
  if(EEPROM.read(ADDR_FLAG_CAL) == MAGIC_ID) {
    EEPROM.get(ADDR_THRESH, finalThresholds);
  } else {
    for(int i=0;i<16;i++) finalThresholds[i]=500; 
  }
  if(EEPROM.read(ADDR_FLAG_SET) == MAGIC_ID) {
    EEPROM.get(ADDR_KP, Kp);
    EEPROM.get(ADDR_KD, Kd);
    EEPROM.get(ADDR_L_SPD, leftBaseSpeed);
    EEPROM.get(ADDR_R_SPD, rightBaseSpeed);
    EEPROM.get(ADDR_M_SPD, maxSpeed);
  } else {
    saveSettings();
  }
}

void saveCalibration() {
  EEPROM.put(ADDR_THRESH, finalThresholds);
  EEPROM.write(ADDR_FLAG_CAL, MAGIC_ID);
}

void saveSettings() {
  EEPROM.put(ADDR_KP, Kp);
  EEPROM.put(ADDR_KD, Kd);
  EEPROM.put(ADDR_L_SPD, leftBaseSpeed);
  EEPROM.put(ADDR_R_SPD, rightBaseSpeed);
  EEPROM.put(ADDR_M_SPD, maxSpeed);
  EEPROM.write(ADDR_FLAG_SET, MAGIC_ID);
}

// ================= MENUS =================
void drawMenu() {
  oled.clear(); oled.set2X(); oled.println(F("MENU")); oled.set1X();
  oled.println(F("TOP: AutoCalib"));
  oled.println(F("RGT: SETTINGS")); 
  oled.println(F("LFT: Test/Del >"));
  
  oled.print(F("Cal:")); oled.print(EEPROM.read(ADDR_FLAG_CAL)==MAGIC_ID ? F("OK") : F("NO"));
  oled.print(F(" Set:")); oled.print(EEPROM.read(ADDR_FLAG_SET)==MAGIC_ID ? F("OK") : F("NO"));
}

void handleMenu() {
  if(digitalRead(BTN_TOP)==LOW){ click(); currentState=CALIBRATING; }
  if(digitalRead(BTN_RIGHT)==LOW){ click(); currentState=CONFIRM_START; drawConfirm(); delay(300); }
  if(digitalRead(BTN_LEFT)==LOW){ click(); currentState=VIEW_GRID; delay(300); }
}

void handleViewGrid() {
  oled.clear(); oled.println(F("GRID 0=W 1=B"));
  while(digitalRead(BTN_LEFT)==HIGH && digitalRead(BTN_TOP)==HIGH) {
    readSensors(); oled.setCursor(0,2);
    for(int k=0;k<7;k++) oled.print(binaryState[displayMap[k]]);
    oled.setCursor(0,4); for(int k=7;k<14;k++) oled.print(binaryState[displayMap[k]]); delay(50);
  }
  if(digitalRead(BTN_LEFT)==LOW){ click(); currentState=DEL_CALIB; drawDelCalib(); delay(300); }
  else{ click(); currentState=MENU; drawMenu(); delay(300); }
}

void drawDelCalib() {
  oled.clear(); oled.println(F("RESET CALIB?"));
  oled.println(F(""));
  oled.println(F("TOP  : YES (Wipe)"));
  oled.println(F("LEFT : NEXT >")); 
}

void handleDeleteCalib() {
  if(digitalRead(BTN_TOP)==LOW){
    EEPROM.write(ADDR_FLAG_CAL, 0); 
    for(int i=0;i<16;i++) finalThresholds[i]=500;
    oled.clear(); oled.println(F("CALIB DELETED")); stopSnd(); delay(1000); currentState=MENU; drawMenu();
  }
  if(digitalRead(BTN_LEFT)==LOW){ click(); currentState=DEL_PID; drawDelPID(); delay(300); }
}

void drawDelPID() {
  oled.clear(); oled.println(F("RESET PID ONLY?")); 
  oled.println(F("(Keep Speed)"));
  oled.println(F("TOP  : YES"));
  oled.println(F("LEFT : BACK >")); 
}

void handleDeletePID() {
  if(digitalRead(BTN_TOP)==LOW){
    Kp = 0.41; Kd = 0.50; // Reset PID defaults
    saveSettings(); 
    oled.clear(); oled.println(F("PID RESET!")); 
    oled.println(F("Speed Saved."));
    stopSnd(); delay(1000); currentState=MENU; drawMenu();
  }
  if(digitalRead(BTN_LEFT)==LOW){ click(); currentState=MENU; drawMenu(); delay(300); }
}

void drawConfirm() {
  oled.clear();
  oled.set2X(); oled.println(F("SETTINGS")); oled.set1X();
  oled.print(F("L:")); oled.print(leftBaseSpeed); 
  oled.print(F(" R:")); oled.println(rightBaseSpeed);
  oled.print(F("P:")); oled.print(Kp);
  oled.print(F(" D:")); oled.println(Kd);
  oled.println(F("TOP/G: GO"));
}

void handleConfirm() {
  if(Serial1.available()){
    char c=Serial1.read(); click(); bool ch=false;
    if(c=='F'){Kp+=0.01;ch=true;} if(c=='B'){Kp-=0.01;ch=true;}
    if(c=='L'){Kd+=0.01;ch=true;} if(c=='S'){Kd-=0.01;ch=true;}
    if(c=='Z') { 
      leftBaseSpeed += 10; if(leftBaseSpeed > 242) leftBaseSpeed = 242;
      rightBaseSpeed = leftBaseSpeed + 15; ch=true;
    }
    if(c=='Y') { 
      leftBaseSpeed -= 10; if(leftBaseSpeed < 0) leftBaseSpeed = 0;
      rightBaseSpeed = leftBaseSpeed + 15; ch=true;
    }
    if(c=='G'){ startSnd(); currentState=RUNNING; digitalWrite(STBY,HIGH); oled.clear(); delay(300); return; }
    if(ch) drawConfirm();
  }
  if(digitalRead(BTN_TOP)==LOW){ startSnd(); currentState=RUNNING; digitalWrite(STBY,HIGH); oled.clear(); delay(300); }
  if(digitalRead(BTN_RIGHT)==LOW){ click(); currentState=MENU; drawMenu(); delay(300); }
}

// ================= RUN =================
void runRobot() {
  checkBluetooth(); readSensors();
  long wSum=0, sum=0;
  for(int i=2;i<=13;i++){ wSum+=(long)sensorValue[i]*(i*100); sum+=sensorValue[i]; }
  
  if(sum!=0) {
    positionVal=wSum/sum; lineLostTime = 0; 
  } else { 
    if(lineLostTime == 0) lineLostTime = millis(); 
    if(millis() - lineLostTime < 150) positionVal = 750; 
    else { if(lastError>0) positionVal=1300; else positionVal=200; }
  }
  
  if(!checkJunctions()){ pidControl(); currentJunction="-"; }
  if(millis()-lastDisplayTime>200){ lastDisplayTime=millis(); updateDashboard(); }
  if(digitalRead(BTN_LEFT)==LOW){ stopSnd(); stopRobot(); saveSettings(); currentState=MENU; drawMenu(); delay(500); }
}

// ================= FINISH LINE HANDLER =================
void handleFinished() {
  stopRobot();
  oled.clear(); oled.set2X(); 
  oled.println(F("FINISHED!")); 
  oled.set1X();
  oled.println(F("Press Left to Reset"));
  
  // Victory Beep (Long)
  beepBlocking(100); delay(100); beepBlocking(100); delay(100); beepBlocking(500);
  
  while(digitalRead(BTN_LEFT) == HIGH) {
    // Wait for user to reset
  }
  currentState = MENU; drawMenu(); delay(500);
}

void updateDashboard() {
  oled.setCursor(0,0); oled.print(F("L:")); oled.print(liveL); oled.print(F(" R:")); oled.print(liveR);
  oled.setCursor(0,2); oled.print(F("MOD:")); 
  if(isWhiteLineMode) oled.print(F("WHT")); else oled.print(F("BLK"));
  oled.print(F(" J:")); oled.print(currentJunction);
  oled.setCursor(0,4); oled.print(F("P:")); oled.print(Kp); oled.print(F(" D:")); oled.print(Kd);
}

void checkBluetooth() {
  if(Serial1.available()){
    char c=Serial1.read(); click();
    if(c=='F')Kp+=0.01; if(c=='B')Kp-=0.01; if(c=='L')Kd+=0.01; if(c=='S')Kd-=0.01;
    if(c=='Z') { 
      leftBaseSpeed += 10; if(leftBaseSpeed > 242) leftBaseSpeed = 242;
      rightBaseSpeed = leftBaseSpeed + 15;
    }
    if(c=='Y') { 
      leftBaseSpeed -= 10; if(leftBaseSpeed < 0) leftBaseSpeed = 0;
      rightBaseSpeed = leftBaseSpeed + 15;
    }
    if(c=='H'){ stopSnd(); stopRobot(); saveSettings(); currentState=MENU; drawMenu(); }
  }
}

int readMux(int ch) {
  long t=0;
  digitalWrite(MUX_S0,muxChannel[ch][0]); digitalWrite(MUX_S1,muxChannel[ch][1]);
  digitalWrite(MUX_S2,muxChannel[ch][2]); digitalWrite(MUX_S3,muxChannel[ch][3]);
  for(int k=0;k<5;k++){ t+=analogRead(MUX_SIG); delayMicroseconds(10); } return t/5;
}

void runCalibration() {
  long tMin[16]; long tMax[16];
  for(int i=0;i<16;i++){ tMin[i]=1023; tMax[i]=0; }
  
  oled.clear(); oled.set2X(); oled.println(F("CALIBRATING..."));
  startSnd(); digitalWrite(STBY, HIGH);

  setMotor(autoCalibSpeed, -autoCalibSpeed); 
  long s = millis();
  while(millis() - s < 1200) {
    for(int i=0;i<16;i++){
      int a=15-i, v=readMux(i); 
      if(v > tMax[a]) tMax[a]=v; 
      if(v < tMin[a]) tMin[a]=v;
    }
  }
  
  stopRobot(); digitalWrite(STBY, LOW);

  for(int i=0;i<16;i++){
    long aMin = tMin[i]; 
    long aMax = tMax[i]; 
    finalThresholds[i] = aMin + ((aMax-aMin)*0.30);
  }
  saveCalibration(); 
  
  oled.clear(); oled.println(F("DONE!")); stopSnd();
  delay(1000); currentState=MENU; drawMenu();
}

void readSensors() {
  int darkSensorCount = 0;
  for(int i=0;i<16;i++){
    int a=15-i, v=readMux(i); sensorRaw[a]=v;
    if(v > finalThresholds[a]) darkSensorCount++;
  }

  // AUTO-INVERSION LOGIC
  // Only switch to Inverted Mode if we see mostly Black (BG) but NOT All Black (Finish Line)
  // "at least 1 sensor would detect line" -> Max dark count is 15.
  if(darkSensorCount > 13 && darkSensorCount < 16) {
    if(!isWhiteLineMode) { isWhiteLineMode = true; } 
  }
  else if(darkSensorCount < 3) {
    if(isWhiteLineMode) { isWhiteLineMode = false; }
  }

  for(int i=0;i<16;i++){
    bool physicallyDark = (sensorRaw[i] > finalThresholds[i]);
    bool lineFound = false;
    if(isWhiteLineMode) lineFound = !physicallyDark;
    else lineFound = physicallyDark;

    if(lineFound) { binaryState[i]=1; sensorValue[i]=1000; } 
    else { binaryState[i]=0; sensorValue[i]=0; }
  }
}

bool checkJunctions() {
  // === FINISH LINE LOGIC ===
  // Count total active sensors
  int totalActive = 0;
  for(int i=0; i<16; i++) if(binaryState[i]) totalActive++;

  // STRICT: Stop ONLY if 16 Sensors see the line AND we are in Normal Mode.
  if(totalActive >= 16 && !isWhiteLineMode) {
    currentState = FINISHED; // Trigger Stop State
    return true;
  }

  // === LEFT TURN ===
  bool patternLeft = (binaryState[4] && binaryState[5] && binaryState[6] && binaryState[7] && binaryState[8]);
  if(patternLeft) {
    currentJunction="LEFT";
    turnLeft(); 
    return true;
  }

  // === RIGHT TURN ===
  bool patternRight = (binaryState[7] && binaryState[8] && binaryState[9] && binaryState[10] && binaryState[11]);
  if(patternRight){ 
    currentJunction="RIGHT"; 
    turnRight(); 
    return true; 
  }
  
  return false;
}

void pidControl() {
  int err=positionVal-750; int P=err, D=err-lastError; lastError=err;
  int corr=(Kp*P)+(Kd*D);
  liveL=constrain(leftBaseSpeed+corr,-maxSpeed,maxSpeed);
  liveR=constrain(rightBaseSpeed-corr,-maxSpeed,maxSpeed);
  setMotor(liveL, liveR);
}

void setMotor(int l, int r) {
  if(l>0){ digitalWrite(AIN1,HIGH); digitalWrite(AIN2,LOW); analogWrite(PWMA,l); }
  else{ digitalWrite(AIN1,LOW); digitalWrite(AIN2,HIGH); analogWrite(PWMA,-l); }
  if(r>0){ digitalWrite(BIN1,LOW); digitalWrite(BIN2,HIGH); analogWrite(PWMB,r); }
  else{ digitalWrite(BIN1,HIGH); digitalWrite(BIN2,LOW); analogWrite(PWMB,-r); }
}

void stopRobot() { digitalWrite(STBY,LOW); setMotor(0,0); }

void turnRight() {
  setMotor(turnSpeedRight,-turnSpeedRight); delay(100);
  while(!binaryState[7] && !binaryState[8]){ readSensors(); setMotor(turnSpeedRight,-turnSpeedRight); }
  setMotor(-100,100); delay(50);
}

void turnLeft() {
  setMotor(-turnSpeedLeft, turnSpeedLeft); delay(100);
  while(!binaryState[7] && !binaryState[8]){ readSensors(); setMotor(-turnSpeedLeft, turnSpeedLeft); }
  setMotor(100,-100); delay(50);
}