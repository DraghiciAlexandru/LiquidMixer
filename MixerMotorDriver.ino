#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <PinChangeInterrupt.h>

// ==================== CONFIGURATION ====================
// L298N Control Pins
const int PIN_PUMP_A_IN1 = 2;  // Channel A Input 1
const int PIN_PUMP_A_IN2 = 3;  // Channel A Input 2
const int PIN_PUMP_B_IN3 = 4;  // Channel B Input 3
const int PIN_PUMP_B_IN4 = 5;  // Channel B Input 4

// Button pins
const int PIN_BTN_UP = 8;
const int PIN_BTN_DOWN = 9;
const int PIN_BTN_LEFT = 12;
const int PIN_BTN_RIGHT = 10;
const int PIN_BTN_ENTER = 7;
const int PIN_POT = A0;

// Constants
const unsigned long DEBOUNCE_MS = 150;
const unsigned long POT_READ_MS = 100;
const int POT_THRESHOLD = 3;

// Bitmasks for buttons
const byte BTN_UP_MASK    = 0x01;
const byte BTN_DOWN_MASK  = 0x02;
const byte BTN_LEFT_MASK  = 0x04;
const byte BTN_RIGHT_MASK = 0x08;
const byte BTN_ENTER_MASK = 0x10;

// ==================== OBJECTS & STATE ====================
LiquidCrystal_I2C lcd(0x27, 16, 2);

enum SystemState {
  MENU_MAIN,
  MENU_MANUAL,
  MENU_PRESET,
  STATE_MIXING,
  STATE_FINISHED
};

struct MachineState {
  SystemState current;
  SystemState last;
  int menuIndex;
  int targetVolume;
  int percentA;
  bool isEditingVolume;
  unsigned long mixStartTime;
  unsigned long durationA;
  unsigned long durationB;
  bool pumpAFinished;
  bool pumpBFinished;
};

MachineState sys = {MENU_MAIN, MENU_MAIN, 0, 100, 50, true, 0, 0, 0, false, false};

// Presets
struct Preset {
  const char* name;
  int volume;
  int percent;
};

const Preset PRESETS[] = {
  {"Classic 50/50", 100, 50},
  {"Strong A 70/30", 150, 70},
  {"Strong B 30/70", 120, 30},
  {"Light 40/60", 80, 40},
  {"Big Batch 200", 200, 50}
};
const int NUM_PRESETS = 5;
int presetIndex = 0;

// ==================== INTERRUPT VARIABLES ====================
volatile byte buttonFlags = 0; 
volatile unsigned long lastInterruptTime = 0;

// ==================== INTERRUPT SERVICE ROUTINES ====================
void handleInterrupt(byte mask) {
  unsigned long now = millis();
  if (now - lastInterruptTime > DEBOUNCE_MS) {
    buttonFlags |= mask;
    lastInterruptTime = now;
  }
}

void isrUp()    { handleInterrupt(BTN_UP_MASK); }
void isrDown()  { handleInterrupt(BTN_DOWN_MASK); }
void isrLeft()  { handleInterrupt(BTN_LEFT_MASK); }
void isrRight() { handleInterrupt(BTN_RIGHT_MASK); }
void isrEnter() { handleInterrupt(BTN_ENTER_MASK); }

// ==================== PUMP CONTROL FUNCTIONS ====================
void turnOnPumpA() {
  // OUT1 = LOW (0V), OUT2 = HIGH (12V) for forward direction
  digitalWrite(PIN_PUMP_A_IN1, LOW);
  digitalWrite(PIN_PUMP_A_IN2, HIGH);
}

void turnOnPumpB() {
  // OUT3 = LOW (0V), OUT4 = HIGH (12V) for forward direction
  digitalWrite(PIN_PUMP_B_IN3, LOW);
  digitalWrite(PIN_PUMP_B_IN4, HIGH);
}

void turnOffPumpA() {
  // Both inputs LOW to stop the pump
  digitalWrite(PIN_PUMP_A_IN1, LOW);
  digitalWrite(PIN_PUMP_A_IN2, LOW);
}

void turnOffPumpB() {
  // Both inputs LOW to stop the pump
  digitalWrite(PIN_PUMP_B_IN3, LOW);
  digitalWrite(PIN_PUMP_B_IN4, LOW);
}

bool isPumpARunning() {
  // Pump A is running if IN1=LOW and IN2=HIGH
  return (digitalRead(PIN_PUMP_A_IN1) == LOW && digitalRead(PIN_PUMP_A_IN2) == HIGH);
}

bool isPumpBRunning() {
  // Pump B is running if IN3=LOW and IN4=HIGH
  return (digitalRead(PIN_PUMP_B_IN3) == LOW && digitalRead(PIN_PUMP_B_IN4) == HIGH);
}

// ==================== SETUP ====================
void setup() {
  Serial.begin(9600);

  // Initialize L298N control pins
  pinMode(PIN_PUMP_A_IN1, OUTPUT);
  pinMode(PIN_PUMP_A_IN2, OUTPUT);
  pinMode(PIN_PUMP_B_IN3, OUTPUT);
  pinMode(PIN_PUMP_B_IN4, OUTPUT);
  
  // Ensure pumps are off at startup
  turnOffPumpA();
  turnOffPumpB();

  // Button pins setup
  pinMode(PIN_BTN_UP, INPUT_PULLUP);
  pinMode(PIN_BTN_DOWN, INPUT_PULLUP);
  pinMode(PIN_BTN_LEFT, INPUT_PULLUP);
  pinMode(PIN_BTN_RIGHT, INPUT_PULLUP);
  pinMode(PIN_BTN_ENTER, INPUT_PULLUP);

  // Attach interrupts
  attachPCINT(digitalPinToPCINT(PIN_BTN_UP), isrUp, FALLING);
  attachPCINT(digitalPinToPCINT(PIN_BTN_DOWN), isrDown, FALLING);
  attachPCINT(digitalPinToPCINT(PIN_BTN_LEFT), isrLeft, FALLING);
  attachPCINT(digitalPinToPCINT(PIN_BTN_RIGHT), isrRight, FALLING);
  attachPCINT(digitalPinToPCINT(PIN_BTN_ENTER), isrEnter, FALLING);

  // LCD setup
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("  LIQUID MIXER  ");
  lcd.setCursor(0, 1);
  lcd.print(" L298N Driver   ");
  delay(1500);
  forceRedraw();
}

// ==================== MAIN LOOP ====================
void loop() {
  byte capturedButtons = 0;
  noInterrupts();
  capturedButtons = buttonFlags;
  buttonFlags = 0;
  interrupts();

  if (capturedButtons != 0) {
    handleButtonLogic(capturedButtons);
  }

  if (sys.current == MENU_MANUAL) {
    handlePotentiometer();
  }

  if (sys.current == STATE_MIXING) {
    runMixingLogic();
  }

  updateScreen();
}

// ==================== LOGIC HANDLERS ====================

void handleButtonLogic(byte btns) {
  if (sys.current == MENU_MAIN) {
    if (btns & (BTN_UP_MASK | BTN_DOWN_MASK)) {
      sys.menuIndex = !sys.menuIndex;
    }
    if (btns & BTN_ENTER_MASK) {
      if (sys.menuIndex == 0) changeState(MENU_MANUAL);
      else changeState(MENU_PRESET);
    }
  }
  else if (sys.current == MENU_MANUAL) {
    if (btns & BTN_RIGHT_MASK) sys.isEditingVolume = false;
    if (btns & BTN_LEFT_MASK) {
       if (sys.isEditingVolume) changeState(MENU_MAIN);
       else sys.isEditingVolume = true;
    }
    if (btns & BTN_ENTER_MASK) startMixing(sys.targetVolume, sys.percentA);
  }
  else if (sys.current == MENU_PRESET) {
    if (btns & BTN_UP_MASK)   presetIndex = (presetIndex - 1 + NUM_PRESETS) % NUM_PRESETS;
    if (btns & BTN_DOWN_MASK) presetIndex = (presetIndex + 1) % NUM_PRESETS;
    if (btns & BTN_LEFT_MASK) changeState(MENU_MAIN);
    if (btns & BTN_ENTER_MASK) {
      startMixing(PRESETS[presetIndex].volume, PRESETS[presetIndex].percent);
    }
  }
  else if (sys.current == STATE_MIXING || sys.current == STATE_FINISHED) {
    if (btns & BTN_LEFT_MASK) {
      stopPumps();
      changeState(MENU_MAIN);
    }
  }
}

void handlePotentiometer() {
  static unsigned long lastRead = 0;
  static int lastRawVal = 0;
  
  if (millis() - lastRead > POT_READ_MS) {
    int raw = analogRead(PIN_POT);
    
    if (abs(raw - lastRawVal) > POT_THRESHOLD) {
      lastRawVal = raw;
      
      if (sys.isEditingVolume) {
        sys.targetVolume = map(raw, 0, 1023, 10, 500);
      } else {
        sys.percentA = map(raw, 0, 1023, 0, 100);
      }
    }
    lastRead = millis();
  }
}

void startMixing(int vol, int pctA) {
  float volA = (vol * pctA) / 100.0;
  float volB = (vol * (100 - pctA)) / 100.0;
  
  // 40ms per ml
  sys.durationA = (unsigned long)(volA * 40);
  sys.durationB = (unsigned long)(volB * 40);
  
  sys.mixStartTime = millis();
  sys.pumpAFinished = false;
  sys.pumpBFinished = false;
  
  // Turn on pumps using L298N control
  turnOnPumpA();
  turnOnPumpB();
  
  changeState(STATE_MIXING);
}

void runMixingLogic() {
  unsigned long elapsed = millis() - sys.mixStartTime;

  if (!sys.pumpAFinished && elapsed >= sys.durationA) {
    turnOffPumpA();
    sys.pumpAFinished = true;
  }
  
  if (!sys.pumpBFinished && elapsed >= sys.durationB) {
    turnOffPumpB();
    sys.pumpBFinished = true;
  }

  if (sys.pumpAFinished && sys.pumpBFinished) {
    changeState(STATE_FINISHED);
  }
}

void stopPumps() {
  turnOffPumpA();
  turnOffPumpB();
}

// ==================== DISPLAY ENGINE ====================

void changeState(SystemState newState) {
  sys.last = sys.current;
  sys.current = newState;
  lcd.clear();
  
  if (newState == MENU_MAIN) {
    sys.menuIndex = 0;
    sys.isEditingVolume = true;  // Reset to editing volume when returning to main
  }
}

void forceRedraw() {
  lcd.clear();
  sys.last = (SystemState)-1;
}

void updateScreen() {
  char line0[17];
  char line1[17];

  switch (sys.current) {
    case MENU_MAIN:
      snprintf(line0, 17, "> LIQUID MIXER <");
      if (sys.menuIndex == 0) snprintf(line1, 17, ">Manual   Preset");
      else                    snprintf(line1, 17, " Manual  >Preset");
      break;

    case MENU_MANUAL:
      if (sys.isEditingVolume) snprintf(line0, 17, "Vol:%3dml <     ", sys.targetVolume);
      else                     snprintf(line0, 17, "Vol:%3dml       ", sys.targetVolume);
      
      if (!sys.isEditingVolume) snprintf(line1, 17, "A:%3d%% B:%3d%% < ", sys.percentA, 100-sys.percentA);
      else                      snprintf(line1, 17, "A:%3d%% B:%3d%%   ", sys.percentA, 100-sys.percentA);
      break;

    case MENU_PRESET:
      snprintf(line0, 17, "Preset %d/%d     ", presetIndex + 1, NUM_PRESETS);
      snprintf(line1, 17, "%-16s", PRESETS[presetIndex].name); 
      break;

    case STATE_MIXING:
      {
        unsigned long maxDur = max(sys.durationA, sys.durationB);
        unsigned long elapsed = millis() - sys.mixStartTime;
        int progress = (maxDur > 0) ? (elapsed * 100) / maxDur : 0;
        if (progress > 100) progress = 100;
        
        snprintf(line0, 17, "Mixing... %3d%%  ", progress);
        snprintf(line1, 17, "A:%s B:%s    ", 
          isPumpARunning() ? "ON " : "off",
          isPumpBRunning() ? "ON " : "off");
      }
      break;
      
    case STATE_FINISHED:
      snprintf(line0, 17, "  DONE MIXING!  ");
      snprintf(line1, 17, "< Back to Menu  ");
      break;
  }
  
  lcd.setCursor(0, 0);
  lcd.print(line0);
  lcd.setCursor(0, 1);
  lcd.print(line1);
}