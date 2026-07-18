/*
  Two N20 Encoder Motors (Left + Right) + L298N + ESP32
  Continuous movement, both motors, live encoder feedback.
  Control via Serial Monitor (115200 baud):
    f = both forward
    b = both backward
    l = turn left  (left motor backward, right motor forward)
    r = turn right (left motor forward, right motor backward)
    s = stop both

  WIRING
  ------
  Motor 1 (LEFT)  +/- -> L298N OUT1/OUT2
  Motor 2 (RIGHT) +/- -> L298N OUT3/OUT4

  L298N IN1 -> ESP32 GPIO27   (Left motor)
  L298N IN2 -> ESP32 GPIO26
  L298N IN3 -> ESP32 GPIO14   (Right motor)
  L298N IN4 -> ESP32 GPIO13   (moved off GPIO12 - strapping pin)

  L298N ENA -> jumper to 5V on board (always ON)
  L298N ENB -> jumper to 5V on board (always ON)
  L298N GND -> ESP32 GND (common ground with motor supply)
  L298N 12V/VCC -> external motor power supply (NOT from ESP32)

  Left Encoder  V/G -> ESP32 3.3V / GND
  Left Encoder  A/B -> ESP32 GPIO34 / GPIO35

  Right Encoder V/G -> ESP32 3.3V / GND
  Right Encoder A/B -> ESP32 GPIO32 / GPIO33
*/

// ---- Left motor driver pins ----
#define IN1 27
#define IN2 26

// ---- Right motor driver pins ----
#define IN3 14
#define IN4 13

// ---- Left encoder pins ----
#define ENC_L_A 34
#define ENC_L_B 35

// ---- Right encoder pins ----
#define ENC_R_A 32
#define ENC_R_B 33

volatile long leftCount = 0;
volatile long rightCount = 0;

const unsigned long PRINT_INTERVAL = 200;
unsigned long lastPrintTime = 0;

void IRAM_ATTR leftEncoderISR() {
  if (digitalRead(ENC_L_B) == HIGH) {
    leftCount++;
  } else {
    leftCount--;
  }
}

void IRAM_ATTR rightEncoderISR() {
  if (digitalRead(ENC_R_B) == HIGH) {
    rightCount++;
  } else {
    rightCount--;
  }
}

void leftForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
}

void leftBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
}

void leftStop() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
}

void rightForward() {
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void rightBackward() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
}

void rightStop() {
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward() {
  leftForward();
  rightForward();
}

void moveBackward() {
  leftBackward();
  rightBackward();
}

void turnLeft() {
  leftBackward();
  rightForward();
}

void turnRight() {
  leftForward();
  rightBackward();
}

void stopAll() {
  leftStop();
  rightStop();
}

void setup() {
  // Force all driver inputs LOW immediately, before anything else,
  // to prevent motor twitch from floating pins during boot.
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  Serial.begin(115200);

  pinMode(ENC_L_A, INPUT);
  pinMode(ENC_L_B, INPUT);
  pinMode(ENC_R_A, INPUT);
  pinMode(ENC_R_B, INPUT);

  // Let everything settle for a moment after boot
  delay(300);

  // Reset counters AFTER settling, so any boot glitch doesn't show up
  leftCount = 0;
  rightCount = 0;

  attachInterrupt(digitalPinToInterrupt(ENC_L_A), leftEncoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(ENC_R_A), rightEncoderISR, RISING);

  stopAll();

  Serial.println("Ready. Send: f=forward b=backward l=left r=right s=stop");
}

void loop() {
  if (Serial.available() > 0) {
    char cmd = Serial.read();

    if (cmd == 'f') {
      moveForward();
      Serial.println(">> FORWARD");
    } else if (cmd == 'b') {
      moveBackward();
      Serial.println(">> BACKWARD");
    } else if (cmd == 'l') {
      turnLeft();
      Serial.println(">> LEFT");
    } else if (cmd == 'r') {
      turnRight();
      Serial.println(">> RIGHT");
    } else if (cmd == 's') {
      stopAll();
      Serial.println(">> STOP");
    }
  }

  unsigned long now = millis();
  if (now - lastPrintTime >= PRINT_INTERVAL) {
    lastPrintTime = now;
    Serial.print("Left: ");
    Serial.print(leftCount);
    Serial.print("   Right: ");
    Serial.println(rightCount);
  }
}