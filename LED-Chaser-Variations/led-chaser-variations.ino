// 11 LEDs wired sequentially from pin 3 to pin 13
const int ledPins[] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13};
const int numLeds = 11;

const int buttonPin = 2;
const int potPin = A0;

int currentMode = 0;
const int totalModes = 5; // 0: Loop, 1: Knight Rider, 2: Fill/Drain, 3: Center-Out, 4: Comet

// Button debounce variables
int lastButtonState = HIGH;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Animation state variables
unsigned long previousMillis = 0;
int stepIndex = 0;
int direction = 1;
bool filling = true;
int brightness[numLeds] = {0};

void setup() {
  for (int i = 0; i < numLeds; i++) {
    pinMode(ledPins[i], OUTPUT);
  }
  pinMode(buttonPin, INPUT_PULLUP);
}

void loop() {
  checkButton();

  // Map potentiometer (0-1023) to speed (15ms fast to 250ms slow)
  int potValue = analogRead(potPin);
  int speedDelay = map(potValue, 0, 1023, 15, 250);

  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= speedDelay) {
    previousMillis = currentMillis;
    runPattern(currentMode);
  }
}

void checkButton() {
  int reading = digitalRead(buttonPin);

  if (reading != lastButtonState) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    static int buttonState = HIGH;
    if (reading != buttonState) {
      buttonState = reading;
      if (buttonState == LOW) {
        currentMode = (currentMode + 1) % totalModes;
        resetPatternState();
      }
    }
  }
  lastButtonState = reading;
}

void resetPatternState() {
  stepIndex = 0;
  direction = 1;
  filling = true;
  for (int i = 0; i < numLeds; i++) {
    brightness[i] = 0;
    digitalWrite(ledPins[i], LOW);
  }
}

void clearAll() {
  for (int i = 0; i < numLeds; i++) {
    digitalWrite(ledPins[i], LOW);
  }
}

void runPattern(int mode) {
  switch (mode) {
    case 0: // 1. Standard One-Way Loop
      clearAll();
      digitalWrite(ledPins[stepIndex], HIGH);
      stepIndex = (stepIndex + 1) % numLeds;
      break;

    case 1: // 2. Knight Rider (Back-and-Forth)
      clearAll();
      digitalWrite(ledPins[stepIndex], HIGH);
      stepIndex += direction;
      if (stepIndex >= numLeds - 1 || stepIndex <= 0) {
        direction = -direction;
      }
      break;

    case 2: // 3. Fill-Up & Drain
      digitalWrite(ledPins[stepIndex], filling ? HIGH : LOW);
      stepIndex++;
      if (stepIndex >= numLeds) {
        stepIndex = 0;
        filling = !filling;
      }
      break;

    case 3: // 4. Center-Out / Converging
      clearAll();
      digitalWrite(ledPins[stepIndex], HIGH);
      digitalWrite(ledPins[numLeds - 1 - stepIndex], HIGH);
      stepIndex++;
      if (stepIndex > numLeds / 2) {
        stepIndex = 0;
      }
      break;

    case 4: // 5. Comet Tail Bounce
      for (int i = 0; i < numLeds; i++) {
        brightness[i] = brightness[i] / 2;
      }
      brightness[stepIndex] = 255;

      for (int i = 0; i < numLeds; i++) {
        analogWrite(ledPins[i], brightness[i]);
      }

      stepIndex += direction;
      if (stepIndex >= numLeds - 1 || stepIndex <= 0) {
        direction = -direction;
      }
      break;
  }
}
