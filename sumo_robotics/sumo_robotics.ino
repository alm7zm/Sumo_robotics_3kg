//--- DIP Switch PINS ---
#define DIP1 6
#define DIP2 7
#define DIP3 8
// --- IR SENSOR PINS ---
#define IR_FRONT 14  // middle sensor
#define IR_LEFT 1    // sensor on the left side
#define IR_RIGHT 12  // sensor on the right side

// --- LINE SENSOR PINS (front corners) ---
#define LINE_FL A5
#define LINE_FR A4

// --- MOTOR PINS ---
#define RM_DIR 13
#define RM_PWM 10
#define LM_DIR 5
#define LM_PWM 9


// --- THRESHOLDS ---
const int LINE_THRESHOLD_Right = 450;  // using a white paper 345 max / on feild 440 /475 cause error
const int LINE_THRESHOLD_Left = 350;   // analog: BELOW = white boundary line using a white paper 330 max/350 error


// --- SPEEDS ---
const int BASE_SPEED = 200;  // search forward speed
const int TURN_SPEED = 255;  // used to avoid edge



// --- TIMING ---
const unsigned long TURN_45_TIME = 80;
const unsigned long TURN_90_TIME = 160;
const unsigned long TURN_180_TIME = 350;  // 30 more than needed

const unsigned long HALF_RING_TIME = 500;
const unsigned long REVERSE_TIME = 250;
// --- TRIGGER COUNTERS ---
// unsigned int triggerCountFL = 0;  // Tracks Left Line sensor triggers
// unsigned int triggerCountFR = 0;  // Tracks Right Line sensor triggers

// --- MOTOR CACHE ---
static int rSpeed = 0;
static int lSpeed = 0;
//inial sensor
bool lineFL = 0;
bool lineFR = 0;
bool opponentFront = 0;
bool opponentLeft = 0;
bool opponentRight = 0;

// Add near other constants
const unsigned long EDGE_COOLDOWN_MS = 1000;   // how long to ignore edges after a turn

// Add global variable (near lineFL, lineFR etc.)
unsigned long edgeCooldownUntil = 0;          // millis() deadline for cooldown

// ==========================================================
// Round Based FUNCTIONS
// ==========================================================
void round1() {
  // charge until until half of the ring(blocking)
  x_forward(255);
  delay(HALF_RING_TIME);
}
void round2() {
  // turn left 45 degree then charge half the ring  (blocking)
  x_left0(TURN_SPEED);
  delay(TURN_45_TIME);
  x_forward(255);
  delay(HALF_RING_TIME);
}
void round3() {
  //turn 180 degree first (blocking)
  x_left0(TURN_SPEED);
  delay(TURN_180_TIME);
  x_forward(255);
  delay(HALF_RING_TIME);
}

// ==========================================================
// MOTOR FUNCTIONS
// ==========================================================
void x_setup() {
  pinMode(RM_DIR, OUTPUT);
  pinMode(RM_PWM, OUTPUT);
  pinMode(LM_DIR, OUTPUT);
  pinMode(LM_PWM, OUTPUT);
}

void x_forward(int speed) {
  if (rSpeed == speed && lSpeed == speed) return;
  digitalWrite(RM_DIR, HIGH);
  digitalWrite(LM_DIR, HIGH);
  analogWrite(RM_PWM, speed);
  analogWrite(LM_PWM, speed);
  rSpeed = lSpeed = speed;
}

void x_backward(int speed) {
  if (rSpeed == -speed && lSpeed == -speed) return;
  digitalWrite(RM_DIR, LOW);
  digitalWrite(LM_DIR, LOW);
  analogWrite(RM_PWM, speed);
  analogWrite(LM_PWM, speed);
  rSpeed = lSpeed = -speed;
}

void x_right0(int speed) {
  if (rSpeed == -speed && lSpeed == speed) return;
  digitalWrite(RM_DIR, LOW);
  digitalWrite(LM_DIR, HIGH);
  analogWrite(RM_PWM, speed);
  analogWrite(LM_PWM, speed);
  rSpeed = -speed;
  lSpeed = speed;
}

void x_left0(int speed) {
  if (rSpeed == speed && lSpeed == -speed) return;
  digitalWrite(RM_DIR, HIGH);
  digitalWrite(LM_DIR, LOW);
  analogWrite(RM_PWM, speed);
  analogWrite(LM_PWM, speed);
  rSpeed = speed;
  lSpeed = -speed;
}

void x_stopMotors() {
  analogWrite(RM_PWM, 0);
  analogWrite(LM_PWM, 0);
  rSpeed = lSpeed = 0;
}

// ==========================================================
// EDGE AVOIDANCE
// Small reverse before every turn — tested and confirmed working
// ==========================================================

void avoidEdge(bool turnDir, unsigned long turnTime) {
  // reverse briefly to clear the line
  x_backward(255);
  delay(REVERSE_TIME);


  // turn away from edge
  if (turnDir) x_right0(TURN_SPEED);
  else x_left0(TURN_SPEED);
  delay(turnTime);
  x_stopMotors();
  // --- COOLDOWN STARTS AFTER MANEUVER ---
  edgeCooldownUntil = millis() + EDGE_COOLDOWN_MS;
}

// ==========================================================
// SETUP — 5 second wait (Microstart module fires here)
// ==========================================================
void setup() {
  Serial.begin(115200);
  pinMode(DIP1, INPUT_PULLUP);
  pinMode(DIP2, INPUT_PULLUP);
  pinMode(DIP3, INPUT_PULLUP);
  bool dip1 = digitalRead(DIP1) == LOW;
  bool dip2 = digitalRead(DIP2) == LOW;
  bool dip3 = digitalRead(DIP3) == LOW;
  x_setup();
  delay(5000);  // mandatory 5 rule


  if (dip1 && !dip2 && !dip3) {
    round1();
  } else if (dip1 && dip2 && !dip3) {
    round2();
  } else if (dip1 && dip2 && dip3) {
    round3();
  }
}

// ==========================================================
// MAIN LOOP
// ==========================================================
void loop() {

  // --- READ LINE SENSORS ---
  // LOW analog value = white line detected
  // int lineFLValue = analogRead(LINE_FL);
  // int lineFRValue = analogRead(LINE_FR);
  if (millis() >= edgeCooldownUntil) {
    lineFL = analogRead(LINE_FL) < LINE_THRESHOLD_Left;
    lineFR = analogRead(LINE_FR) < LINE_THRESHOLD_Right;
    // Serial.print("the value for Right sensor is ");
    // Serial.println(lineFRValue);
    // Serial.print("the value for Left sensor is ");
    // Serial.println(lineFLValue);
    // delay(500);



    if (lineFL && lineFR) {
      // Both corners hit the line simultaneously
      // Serial.println("Edge: BOTH corners → reversing then turning right");
      // triggerCountFL++;
      // triggerCountFR++;
      avoidEdge(1, TURN_180_TIME);
      lineFL = 0;
      lineFR = 0;

    } else if (lineFL) {
      // triggerCountFL++;  // Increase left line counter
      // Serial.print("Edge: left corner → right 180 | Left Line Hits: ");
      // Serial.println(triggerCountFL);
      avoidEdge(1, TURN_180_TIME);
      lineFL = 0;
      lineFR = 0;

    } else if (lineFR) {
      // triggerCountFR++;  // Increase right line counter
      // Serial.print("Edge: right corner → left 180 | Right Line Hits: ");
      // Serial.println(triggerCountFR);
      avoidEdge(0, TURN_180_TIME);
      lineFL = 0;
      lineFR = 0;
    }
  }

  // --- READ IR SENSORS ---
  opponentFront = digitalRead(IR_FRONT);
  opponentLeft = digitalRead(IR_LEFT);
  opponentRight = digitalRead(IR_RIGHT);

  if (opponentFront) {
    // front triggered → charge at max speed regardless of other sensors
    //Serial.println("Track: front");
    x_forward(200);


  } else if (opponentLeft && opponentRight) {
    // both sides, no front → turn left until front triggers
    //Serial.println("both- going left");
    x_left0(150);

  } else if (opponentLeft) {
    // left only → turn left until front triggers
    //Serial.println("Track: left → turning left");
    x_left0(150);

  } else if (opponentRight) {
    // right only → turn right until front triggers
    //Serial.println("Track: right → turning right");
    x_right0(150);

  } else if (!opponentLeft && !opponentRight && !opponentFront) {
    //Serial.println("Track:  nothing");
    x_forward(160);
  }
}
