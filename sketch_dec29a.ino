/*
 * OBSTACLE AVOIDER - Simple reactive logic
 * RIGHT sensor detects → Turn LEFT (away from obstacle)
 * LEFT sensor detects → Turn RIGHT (away from obstacle)
 * FRONT sensor detects → Turn RIGHT (default)
 * 
 * Emergency checks: Alternating every 0.5s
 * Environment scan: 3.75s after last emergency check
 */

// --- PIN DEFINITIONS ---
#define TRIG_FRONT 5
#define ECHO_FRONT 18
#define TRIG_LEFT 19
#define ECHO_LEFT 21
#define TRIG_RIGHT 22
#define ECHO_RIGHT 23

#define BUZZER_PIN 15

#define ENA 25
#define IN1 26
#define IN2 27
#define ENB 33
#define IN3 32
#define IN4 4

// --- SETTINGS ---
#define LEFT_MOTOR_SPEED 100
#define RIGHT_MOTOR_SPEED 110
#define TURN_SPEED 120
#define TURN_DELAY 600
#define FRONT_OBSTACLE_DISTANCE 25
#define LEFT_OBSTACLE_DISTANCE 20
#define RIGHT_EMERGENCY_DISTANCE 20
#define LEFT_EMERGENCY_DISTANCE 20

unsigned long lastLeftCheck = 0;
unsigned long lastRightCheck = 500;  // Start 500ms offset
unsigned long lastEmergencyCheck = 0;
unsigned long lastEnvironmentCheck = 0;

// STUCK DETECTION
unsigned long lastMovementTime = 0;
int lastFrontDistance = 999;
#define STUCK_TIMEOUT 3000  // 3 seconds without movement = stuck
#define MOVEMENT_THRESHOLD 5  // Distance must change by 5cm to count as movement

#define LEFT_CHECK_INTERVAL 1000
#define RIGHT_CHECK_INTERVAL 1000
#define ENVIRONMENT_CHECK_DELAY 3750
#define ENVIRONMENT_PAUSE_TIME 1500

void setup() {
  Serial.begin(115200);
  
  // Ultrasonic sensors
  pinMode(TRIG_FRONT, OUTPUT);
  pinMode(ECHO_FRONT, INPUT);
  pinMode(TRIG_LEFT, OUTPUT);
  pinMode(ECHO_LEFT, INPUT);
  pinMode(TRIG_RIGHT, OUTPUT);
  pinMode(ECHO_RIGHT, INPUT);
  
  // Buzzer
  pinMode(BUZZER_PIN, OUTPUT);
  
  // Motor pins
  pinMode(ENA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  
  // Startup beep
  digitalWrite(BUZZER_PIN, HIGH);
  delay(100);
  digitalWrite(BUZZER_PIN, LOW);
  
  delay(2000);
  Serial.println("=== OBSTACLE AVOIDER READY ===");
  Serial.println("RIGHT obstacle -> Turn LEFT");
  Serial.println("LEFT obstacle -> Turn RIGHT");
  Serial.println("FRONT obstacle -> Turn RIGHT");
}

int getDistance(int trigPin, int echoPin) {
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);
  
  long duration = pulseIn(echoPin, HIGH, 25000);
  if (duration == 0) return 999;
  
  int distance = duration * 0.034 / 2;
  return distance;
}

void moveForward() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, LEFT_MOTOR_SPEED);
  analogWrite(ENB, RIGHT_MOTOR_SPEED);
}

void moveBackward() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, LEFT_MOTOR_SPEED);
  analogWrite(ENB, RIGHT_MOTOR_SPEED);
}

void stopCar() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void turnLeft() {
  stopCar();
  delay(100);
  
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, TURN_SPEED);
  analogWrite(ENB, TURN_SPEED);
  delay(TURN_DELAY);
  
  stopCar();
  delay(100);
}

void turnRight() {
  stopCar();
  delay(100);
  
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, TURN_SPEED);
  analogWrite(ENB, TURN_SPEED);
  delay(TURN_DELAY);
  
  stopCar();
  delay(100);
}

// 180 degree turn for when stuck
void turn180() {
  stopCar();
  delay(100);
  
  Serial.println(">>> EXECUTING 180° TURN <<<");
  
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  analogWrite(ENA, TURN_SPEED);
  analogWrite(ENB, TURN_SPEED);
  delay(TURN_DELAY * 2);  // Double the normal turn time for 180°
  
  stopCar();
  delay(100);
  
  Serial.println(">>> 180° TURN COMPLETE <<<");
}

void emergencyBeep() {
  for (int i = 0; i < 3; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(80);
    digitalWrite(BUZZER_PIN, LOW);
    delay(80);
  }
}

void warningBeep() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(150);
  digitalWrite(BUZZER_PIN, LOW);
}

void loop() {
  // Always check front sensor
  int frontDistance = getDistance(TRIG_FRONT, ECHO_FRONT);

  Serial.print("F:");
  Serial.print(frontDistance);
  Serial.print("cm");

  unsigned long currentTime = millis();
  bool emergencyTriggered = false;
  
  // STUCK DETECTION - Check if robot hasn't moved in 3 seconds
  if (abs(frontDistance - lastFrontDistance) > MOVEMENT_THRESHOLD) {
    // Robot is moving - reset timer
    lastMovementTime = currentTime;
    lastFrontDistance = frontDistance;
  } else {
    // No significant movement detected
    if (currentTime - lastMovementTime > STUCK_TIMEOUT) {
      Serial.println("\n*** STUCK DETECTED! No movement for 3s ***");
      emergencyBeep();
      stopCar();
      delay(500);
      
      // Back up first
      Serial.println(">>> Backing up...");
      moveBackward();
      delay(800);
      stopCar();
      delay(300);
      
      // Execute 180° turn
      turn180();
      
      // Reset stuck detection
      lastMovementTime = currentTime;
      lastFrontDistance = getDistance(TRIG_FRONT, ECHO_FRONT);
      delay(500);
      return;
    }
  }
  
  // ENVIRONMENT CHECK - 3.75s after last emergency check
  if (currentTime - lastEmergencyCheck >= ENVIRONMENT_CHECK_DELAY) {
    lastEnvironmentCheck = currentTime;
    lastEmergencyCheck = currentTime;
    
    Serial.println("\n>>> ENVIRONMENT SCAN <<<");
    stopCar();
    delay(200);
    
    int scanFront = getDistance(TRIG_FRONT, ECHO_FRONT);
    delay(50);
    int scanLeft = getDistance(TRIG_LEFT, ECHO_LEFT);
    delay(50);
    int scanRight = getDistance(TRIG_RIGHT, ECHO_RIGHT);
    
    Serial.print("F:");
    Serial.print(scanFront);
    Serial.print("cm L:");
    Serial.print(scanLeft);
    Serial.print("cm R:");
    Serial.print(scanRight);
    Serial.println("cm");
    
    delay(ENVIRONMENT_PAUSE_TIME);
    Serial.println("=== RESUMING ===");
  }
  
  // LEFT EMERGENCY CHECK - Every 1 second
  // LEFT detects obstacle → Turn RIGHT (away from it)
  if (currentTime - lastLeftCheck >= LEFT_CHECK_INTERVAL) {
    lastLeftCheck = currentTime;
    lastEmergencyCheck = currentTime;
    
    int leftDistance = getDistance(TRIG_LEFT, ECHO_LEFT);
    Serial.print(" L:");
    Serial.print(leftDistance);
    Serial.print("cm");
    
    if (leftDistance < LEFT_EMERGENCY_DISTANCE) {
      emergencyTriggered = true;
      Serial.println(" LEFT-EMG! -> TURN RIGHT");
      emergencyBeep();
      
      stopCar();
      delay(200);
      turnRight();  // Turn AWAY from left obstacle
      delay(300);
      return;
    }
  }

  // RIGHT EMERGENCY CHECK - Every 1 second, offset by 500ms
  // RIGHT detects obstacle → Turn LEFT (away from it)
  if (!emergencyTriggered && currentTime - lastRightCheck >= RIGHT_CHECK_INTERVAL) {
    lastRightCheck = currentTime;
    lastEmergencyCheck = currentTime;
    
    int rightDistance = getDistance(TRIG_RIGHT, ECHO_RIGHT);
    Serial.print(" R:");
    Serial.print(rightDistance);
    Serial.print("cm");
    
    if (rightDistance < RIGHT_EMERGENCY_DISTANCE) {
      emergencyTriggered = true;
      Serial.println(" RIGHT-EMG! -> TURN LEFT");
      emergencyBeep();
      
      stopCar();
      delay(200);
      turnLeft();  // Turn AWAY from right obstacle
      delay(300);
      return;
    }
  }

  Serial.println();

  // FRONT OBSTACLE HANDLING
  // FRONT detects obstacle → Turn RIGHT (default)
  if (frontDistance < FRONT_OBSTACLE_DISTANCE) {
    Serial.println(">>> FRONT OBSTACLE! -> TURN RIGHT");
    warningBeep();
    
    stopCar();
    delay(300);
    turnRight();  // Always turn RIGHT for front obstacles
    delay(300);
  } 
  else {
    // Path is clear - move forward
    moveForward();
  }

  delay(50);
}