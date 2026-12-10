// --- Pin Definitions ---
const int rainAnalogPin = A0;   // Rain sensor analog output
const int sw420Pin      = 2;    // SW-420 vibration sensor digital output
const int motorIn1      = 8;    // Motor driver IN1 (Close direction)
const int motorIn2      = 9;    // Motor driver IN2 (Open direction)
const int motorEnable   = 10;   // Motor driver ENA (PWM speed control)

// --- Calibration & Timing Settings ---
const int rainThreshold     = 500;   // Below 500 = Raining (0 = wet, 1023 = dry)
const int motorSpeed        = 200;   // Speed from 0 to 255
const unsigned long runTime = 3000;  // Time (ms) motor runs to fully open/close

// --- Vibration Sensitivity Setting (Software) ---
// Each loop takes ~100ms. 
// 1 = instant trigger on any tap | 5 = ~0.5 sec of shaking | 10 = ~1.0 sec of heavy shaking
const int vibrationLimit    = 5;     
int vibrationCount          = 0;     // Tracks ongoing vibration

// --- State Variables ---
bool isWindowClosed = false;
bool manualOverride = false;

void setup() {
  Serial.begin(9600);

  pinMode(sw420Pin, INPUT);
  pinMode(motorIn1, OUTPUT);
  pinMode(motorIn2, OUTPUT);
  pinMode(motorEnable, OUTPUT);

  stopMotor();
  Serial.println("Automated Window System Ready.");
  Serial.println("Commands: 'open', 'close', or 'auto'");
}

void loop() {
  // 1. Check for Serial Monitor Commands
  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();

    if (command == "open") {
      manualOverride = true;
      if (isWindowClosed) {
        Serial.println(">> Manual Command: Opening window...");
        openWindow();
        isWindowClosed = false;
      } else {
        Serial.println(">> Window is already OPEN.");
      }
    } 
    else if (command == "close") {
      manualOverride = true;
      if (!isWindowClosed) {
        Serial.println(">> Manual Command: Closing window...");
        closeWindow();
        isWindowClosed = true;
      } else {
        Serial.println(">> Window is already CLOSED.");
      }
    } 
    else if (command == "auto") {
      manualOverride = false;
      Serial.println(">> Switched back to AUTO sensor mode.");
    }
  }

  // 2. Read Rain Sensor
  int rainValue = analogRead(rainAnalogPin);
  bool isRaining = (rainValue < rainThreshold);

  // 3. Read SW-420 & Accumulate Vibration Level
  if (digitalRead(sw420Pin) == HIGH) {
    vibrationCount++;   // Increase count while vibrating
  } else {
    vibrationCount = 0; // Reset immediately when vibration stops
  }

  bool isHeavyVibration = (vibrationCount >= vibrationLimit);

  // 4. Automatic Sensor Logic
  if (isRaining || isHeavyVibration) {
    if (!isWindowClosed) {
      Serial.println("!! Alert! Closing window...");
      closeWindow();
      isWindowClosed = true;
      manualOverride = false;
    }
    vibrationCount = 0; // Reset counter after triggering
  } 
  else if (!manualOverride) {
    if (isWindowClosed) {
      Serial.println("Conditions clear. Auto-opening window...");
      openWindow();
      isWindowClosed = false;
    }
  }

  // 5. Display Current Status & Vibration Count
  Serial.print("Window: ");
  Serial.print(isWindowClosed ? "[CLOSED]" : "[OPEN]  ");
  Serial.print(" | Rain: ");
  Serial.print(rainValue);
  Serial.print(" | Vib Level: ");
  Serial.print(vibrationCount);
  Serial.print("/");
  Serial.println(vibrationLimit);

  delay(100); // Faster loop (100ms) for accurate vibration counting
}

// --- Motor Helper Functions ---

void closeWindow() {
  analogWrite(motorEnable, motorSpeed);
  digitalWrite(motorIn1, HIGH);
  digitalWrite(motorIn2, LOW);
  delay(runTime);
  stopMotor();
}

void openWindow() {
  analogWrite(motorEnable, motorSpeed);
  digitalWrite(motorIn1, LOW);
  digitalWrite(motorIn2, HIGH);
  delay(runTime);
  stopMotor();
}

void stopMotor() {
  digitalWrite(motorIn1, LOW);
  digitalWrite(motorIn2, LOW);
  analogWrite(motorEnable, 0);
}