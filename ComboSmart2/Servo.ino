
const int servoSensorPin = A1;
const int servoPin = 9;

const uint16_t LOCKED = 1700;
const uint16_t UNLOCKED = 3500;

// Blockage settings
const int SPIKE_START = 100;
const unsigned long HOLD_TIME = 300;

// Timing settings
const unsigned long MOVE_WINDOW = 2000;
const unsigned long RETRY_DELAY = 3000;

// Servo position tracking
uint16_t currentPosition = LOCKED;
uint16_t previousPosition = LOCKED;
uint16_t requestedPosition = LOCKED;

// Blockage detection
bool watchingSpike = false;
bool blockageDetected = false;
unsigned long highStart = 0;

// Movement tracking
bool movementActive = false;
bool retryPending = false;

unsigned long moveStart = 0;
unsigned long retryAt = 0;


// Reset blockage detection
void resetDetection()
{
  watchingSpike = false;
  blockageDetected = false;
  highStart = 0;
}


// Start moving the servo
void startServoMove(uint16_t position)
{
  previousPosition = currentPosition;

  OCR1A = position;
  currentPosition = position;

  movementActive = true;
  moveStart = millis();

  resetDetection();

  if (position == LOCKED)
  {
    Serial.println("Moving to LOCKED");
  }
  else
  {
    Serial.println("Moving to UNLOCKED");
  }
}


// Set up Timer1 for servo PWM
void setupServo()
{
  pinMode(servoPin, OUTPUT);
  pinMode(servoSensorPin, INPUT);

  // Clear Timer1 registers
  TCCR1A = 0;
  TCCR1B = 0;
  TCNT1 = 0;

  // Set Timer1 maximum count
  ICR1 = 39999;

  // Fast PWM Mode 14
  TCCR1A |= (1 << WGM11);
  TCCR1B |= (1 << WGM12) | (1 << WGM13);

  // Non-inverting PWM on pin 9
  TCCR1A |= (1 << COM1A1);

  // Prescaler = 8
  TCCR1B |= (1 << CS11);

  // Keep current servo position
  OCR1A = currentPosition;
}


// Move servo to locked position
void lockServo()
{
  // Only start a new movement if the target changed
  if (requestedPosition != LOCKED)
  {
    requestedPosition = LOCKED;
    retryPending = false;

    if (currentPosition != LOCKED)
    {
      startServoMove(LOCKED);
    }
  }
}


// Move servo to unlocked position
void unlockServo()
{
  // Only start a new movement if the target changed
  if (requestedPosition != UNLOCKED)
  {
    requestedPosition = UNLOCKED;
    retryPending = false;

    if (currentPosition != UNLOCKED)
    {
      startServoMove(UNLOCKED);
    }
  }
}


// Check servo current for blockage
void checkServoBlockage()
{
  unsigned long currentTime = millis();

  // Retry the movement after waiting
  if (retryPending && currentTime >= retryAt)
  {
    retryPending = false;

    Serial.println("Retrying servo movement");

    startServoMove(requestedPosition);
  }

  // Only monitor while the servo is moving
  if (!movementActive)
  {
    return;
  }

  int sensorValue = analogRead(servoSensorPin);

  // Start watching when current rises
  if (sensorValue >= SPIKE_START)
  {
    if (!watchingSpike)
    {
      watchingSpike = true;
      highStart = currentTime;
    }

    // Check how long the reading stays high
    if (currentTime - highStart >= HOLD_TIME)
    {
      blockageDetected = true;
    }
  }
  else
  {
    watchingSpike = false;
    highStart = 0;
  }

  // Return servo if blockage was detected
  if (blockageDetected)
  {
    Serial.println("BLOCKAGE DETECTED");

    // Return to previous position
    OCR1A = previousPosition;
    currentPosition = previousPosition;

    movementActive = false;

    resetDetection();

    // Schedule another attempt
    retryPending = true;
    retryAt = currentTime + RETRY_DELAY;

    Serial.println("Returning to previous position");
    Serial.println("Retrying in 3 seconds");

    return;
  }

  // Stop monitoring after the movement window
  if (currentTime - moveStart >= MOVE_WINDOW)
  {
    movementActive = false;

    resetDetection();

    Serial.println("Servo movement complete");
  }
}
