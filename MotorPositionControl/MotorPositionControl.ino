// Motor Position Control
// For Control Engineering Project (CSE 371)

#include <PID_v1.h>

// Motor Control Pins
const int enA = 9;   // PWM control pin
const int IN1 = 5;   // Direction control 1
const int IN2 = 6;   // Direction control 2

// Encoder Pins
#define ENCODER_PIN_A 2  // Must be an interrupt pin (2 or 3 on Arduino Uno)
#define ENCODER_PIN_B 3  // Also using interrupt for optimal performance

// System Parameters
const int PPR = 488;                    // Pulses per revolution - adjust based on your encoder

// Tuned PID gains
double Kp = 60.2;                        // Proportional gain
double Ki = 2.8;                        // Integral gain
double Kd = 0.65;                        // Derivative gain



volatile long encoderCount = 0;         // Current encoder position
volatile long encoderOffset = 0;        // Offset for zero position reset
volatile byte lastEncoded = 0;          // Last encoded state for encoder
double currentAngle = 0;                // Current angle in degrees
double targetAngle = 0;                 // Target angle in degrees
double motorPower = 0;                  // Motor PWM (-200 to 200)

// Create PID instance
PID myPID(&currentAngle, &motorPower, &targetAngle, Kp, Ki, Kd, DIRECT);

// Experiment timing (no sample logging)
unsigned long startTime = 0;            // Start time of experiment
bool experimentRunning = false;         // Flag to indicate if experiment is running

void setup() {
  // Initialize serial communication
  Serial.begin(115200);
  
  // Initialize motor control pins
  pinMode(enA, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  
  // Initialize encoder pins
  pinMode(ENCODER_PIN_A, INPUT_PULLUP);
  pinMode(ENCODER_PIN_B, INPUT_PULLUP);
  
  // Get initial encoder state
  lastEncoded = (digitalRead(ENCODER_PIN_A) << 1) | digitalRead(ENCODER_PIN_B);
  
  // Attach interrupts for encoder - Using CHANGE to capture all transitions
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_A), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(ENCODER_PIN_B), encoderISR, CHANGE);
  
  // Configure PID
  myPID.SetMode(AUTOMATIC);
  myPID.SetOutputLimits(-200, 200);  // Motor PWM range
  myPID.SetSampleTime(10);           // PID calculation interval in ms
  
  // Initial motor state
  stopMotor();
  
  // Display instructions
  Serial.println("Motor Position Control System");
  Serial.println("Commands:");
  Serial.println("  '<angle>' - Set target angle (0-360 degrees) by entering a number directly");
  Serial.println("  'R' - Reset zero position (makes current position the new zero)");
}

void loop() {
  // Update current angle from encoder position
  currentAngle = ((encoderCount - encoderOffset) * 360.0) / (PPR * 4); // Multiply by 4 for quadrature encoding
  
  // Calculate PID output
  myPID.Compute();
  
  // Apply motor control
  setMotor(motorPower);
  
  // Process serial commands
  processSerialCommands();
}

// Improved encoder ISR using state transition table from Arduino forum
void encoderISR() {
  byte encoded = (digitalRead(ENCODER_PIN_A) << 1) | digitalRead(ENCODER_PIN_B);
  byte sum = (lastEncoded << 2) | encoded;
  
  // State transition table for quadrature decoding
  if(sum == 0b1101 || sum == 0b0100 || sum == 0b0010 || sum == 0b1011) {
    encoderCount++;
  } else if(sum == 0b1110 || sum == 0b0111 || sum == 0b0001 || sum == 0b1000) {
    encoderCount--;
  }
  
  lastEncoded = encoded; // Store this value for next time
}

// Set motor speed and direction
void setMotor(double motorPower) {
  if (motorPower > 0) {
    // Clockwise rotation
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    analogWrite(enA, min(abs(motorPower), 255));
  } else if (motorPower < 0) {
    // Counter-clockwise rotation
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    analogWrite(enA, min(abs(motorPower), 255));
  } else {
    // Stop
    stopMotor();
  }
}

// Stop motor
void stopMotor() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  analogWrite(enA, 0);
}

// Process commands from serial monitor
void processSerialCommands() {
  if (Serial.available() > 0) {
    char cmd = Serial.peek(); // Peek at the first character without removing it
    
    // Debug: Print what character was received
    Serial.print("Received character: ");
    Serial.println(cmd);
    
    // Special case for the reset command - check for it first
    if (cmd == 'R' || cmd == 'r') {
      // Consume the character
      Serial.read();
      
      Serial.println("Processing RESET command...");
      
      // Stop the motor before resetting to prevent unwanted movement
      stopMotor();
      
      // Reset zero position
      // Store current encoder count as offset
      encoderOffset = encoderCount;
      
      // Display confirmation
      Serial.println("Zero position reset. Current position is now 0 degrees.");
      Serial.print("Absolute encoder position: ");
      Serial.println(encoderCount);
      
      // Force current angle to be 0 for this cycle
      currentAngle = 0;
      
      // Reset the target angle to match the new zero position
      targetAngle = 0;
      
      // Reset PID to clear accumulated error
      myPID.SetMode(MANUAL);
      motorPower = 0;  // Ensure no residual power
      myPID.SetMode(AUTOMATIC);
      
      Serial.println("Target angle reset to 0");
      
      // Clear any remaining characters in the buffer
      while (Serial.available() > 0) {
        Serial.read();
      }
      return;
    }
    
    // Check if the first character is a digit or a decimal point
    if (isDigit(cmd) || cmd == '.') {
      // Direct angle input - read the number
      targetAngle = Serial.parseFloat();
      // Constrain angle to valid range
      targetAngle = constrain(targetAngle, 0, 360);
      
      Serial.print("Target angle set to: ");
      Serial.println(targetAngle);
      
      // Start experiment when new target is set
      if (!experimentRunning) {
        experimentRunning = true;
        startTime = millis();
        Serial.println("Experiment started!");
      }
      
      // Clear any remaining characters in the buffer
      while (Serial.available() > 0) {
        Serial.read();
      }
      return;
    }
    
    // If not a number or reset, proceed with other command character processing
    cmd = Serial.read();
    
    switch (cmd) {
      case 'S':
      case 's':
        // Set target angle
        targetAngle = Serial.parseFloat();
        // Constrain angle to valid range
        targetAngle = constrain(targetAngle, 0, 360);
        
        Serial.print("Target angle set to: ");
        Serial.println(targetAngle);
        
        // Start experiment when new target is set
        if (!experimentRunning) {
          experimentRunning = true;
          startTime = millis();
          Serial.println("Experiment started!");
        }
        break;
    }
  }
}
