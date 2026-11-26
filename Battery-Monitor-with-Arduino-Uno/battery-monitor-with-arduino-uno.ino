/*
  Smart Li-ion (18650) Battery Monitor - 16x2 I2C LCD version
  Board  : Arduino Uno
  Display: 16x2 LCD with PCF8574 I2C backpack (address 0x27 or 0x3F)
  Sense  : Voltage divider (R1 + R2) -> A0

  Library (Library Manager):
    - LiquidCrystal I2C  (by Frank de Brabander)
*/

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define LCD_ADDR 0x27            // change to 0x3F if the screen stays blank
LiquidCrystal_I2C lcd(LCD_ADDR, 16, 2);

// ---------- Settings ----------
const int   BAT_PIN = A0;
const float VREF    = 5.00;      // measure Uno 5V pin with a multimeter and enter it here
const float R1      = 10000.0;   // top resistor (battery + side to A0)
const float R2      = 10000.0;   // bottom resistor (A0 to GND)
const float CALIB   = 1.00;      // fine-tune: (multimeter voltage / displayed voltage)
const int   SAMPLES = 30;

// Li-ion resting voltage -> percentage (must stay in descending order)
const float vTable[] = {4.20, 4.11, 4.02, 3.95, 3.87, 3.84, 3.80, 3.77, 3.73, 3.69, 3.61, 3.27};
const int   pTable[] = { 100,   90,   80,   70,   60,   50,   40,   30,   20,   10,    5,    0};
const int   TABLE_N  = sizeof(vTable) / sizeof(vTable[0]);

// ---------- Custom characters for the progress bar ----------
// Char 0..5 = cell with 0..5 columns filled (top/bottom lines form the outline)
void createBarChars() {
  for (int n = 0; n <= 5; n++) {
    uint8_t fill = 0;
    for (int c = 0; c < n; c++) fill |= (1 << (4 - c));   // fill from the left
    uint8_t ch[8];
    ch[0] = 0x1F;
    ch[7] = 0x1F;
    for (int r = 1; r <= 6; r++) ch[r] = fill | 0x00;
    lcd.createChar(n, ch);
  }
}

// ---------- Functions ----------
float readBatteryVoltage() {
  long sum = 0;
  for (int i = 0; i < SAMPLES; i++) {
    sum += analogRead(BAT_PIN);
    delay(2);
  }
  float adc  = sum / (float)SAMPLES;
  float vPin = adc * VREF / 1023.0;
  return vPin * ((R1 + R2) / R2) * CALIB;
}

int voltageToPercent(float v) {
  if (v >= vTable[0]) return 100;
  if (v <= vTable[TABLE_N - 1]) return 0;
  for (int i = 0; i < TABLE_N - 1; i++) {
    if (v <= vTable[i] && v > vTable[i + 1]) {
      float span = vTable[i] - vTable[i + 1];
      float frac = (v - vTable[i + 1]) / span;
      return pTable[i + 1] + (int)(frac * (pTable[i] - pTable[i + 1]));
    }
  }
  return 0;
}

void drawScreen(float v, int pct) {
  if (v < 2.5) {                       // no battery connected
    lcd.setCursor(0, 0);
    lcd.print("No Battery      ");
    lcd.setCursor(0, 1);
    lcd.print("                ");
    return;
  }

  // Row 0: voltage
  lcd.setCursor(0, 0);
  lcd.print("Battery: ");
  lcd.print(v, 2);
  lcd.print("V  ");

  // Row 1: 10-cell bar (50 columns total) + percentage
  int columns = (pct * 50) / 100;
  lcd.setCursor(0, 1);
  for (int i = 0; i < 10; i++) {
    int n = columns - i * 5;
    if (n < 0) n = 0;
    if (n > 5) n = 5;
    lcd.write((uint8_t)n);
  }
  lcd.print(" ");
  char buf[6];
  sprintf(buf, "%3d%% ", pct);
  lcd.print(buf);
}

// ---------- Main ----------
void setup() {
  Serial.begin(9600);
  lcd.init();
  lcd.backlight();
  lcd.clear();
  lcd.setCursor(3,0);
  lcd.print("Tech Trends");
  lcd.setCursor(3,1);
  lcd.print("Shameer");
  delay(5000);
  lcd.clear();
  createBarChars();
  lcd.clear();
}

void loop() {
  float v   = readBatteryVoltage();
  int   pct = voltageToPercent(v);

  Serial.print(v, 2);
  Serial.print(" V  ");
  Serial.print(pct);
  Serial.println(" %");

  drawScreen(v, pct);
  delay(500);
}
