/*
- ========================================================
-              ARDUINO RECEIVER(RX) CODE    
- =========================================================
 */

#include <Wire.h>
#include <LiquidCrystal_I2C.h>

#define BIT_RATE_KBPS   10        // Test Bit Rate 
#define FRAME_BITS      10000UL   // Payload bits per test frame

#define RX_CLEAN_PIN    2         // Pin D2 
#define BIT_CLOCK_PIN   3         // Pin D3 
#define FRAME_SYNC_PIN  4         // Pin D4 
#define SEL0_PIN        5         // Pin D5 
#define SEL1_PIN        6         // Pin D6 

const uint16_t BIT_PERIOD_US  = 1000 / BIT_RATE_KBPS;  // 100 us at 10 kbps
const uint16_t QUARTER_BIT_US = BIT_PERIOD_US / 4;     // 25 us half-bit center offset
const uint16_t PRBS_SEED      = 0xACE1 & 0x7FFF;       

LiquidCrystal_I2C lcd(0x27, 16, 2);

uint8_t nextPRBSBit(uint16_t &state) {
  uint8_t outBit  = state & 0x01;
  uint16_t newBit = ((state >> 0) ^ (state >> 1)) & 0x01;
  state = (state >> 1) | (newBit << 14);
  return outBit;
}

void setup() {
  pinMode(RX_CLEAN_PIN, INPUT);
  pinMode(BIT_CLOCK_PIN, INPUT);
  pinMode(FRAME_SYNC_PIN, INPUT);
  pinMode(SEL0_PIN, INPUT);
  pinMode(SEL1_PIN, INPUT);

  Serial.begin(9600);
  Serial.println(F("=== WIRED LINE-CODE BER ANALYZER ==="));
  Serial.print(F("Bit Rate: "));
  Serial.print(BIT_RATE_KBPS);
  Serial.println(F(" kbps | Waiting for FRAME_SYNC..."));
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("LINE-CODE TESTER"));
  lcd.setCursor(0, 1);
  lcd.print(F("Syncing...      "));
}

void loop() {
  while (digitalRead(FRAME_SYNC_PIN) == LOW);
  while (digitalRead(FRAME_SYNC_PIN) == HIGH);

  uint8_t sel0 = digitalRead(SEL0_PIN);
  uint8_t sel1 = digitalRead(SEL1_PIN);
  uint8_t mode = (sel1 << 1) | sel0;

  uint16_t lfsr   = PRBS_SEED;
  uint32_t errors = 0;

  cli();
  for (uint32_t i = 0; i < FRAME_BITS; i++) {
    while (digitalRead(BIT_CLOCK_PIN) == LOW) {
      if (digitalRead(FRAME_SYNC_PIN) == HIGH) { sei(); return; }  
    }
    delayMicroseconds(QUARTER_BIT_US);
    uint8_t s1 = digitalRead(RX_CLEAN_PIN);

    while (digitalRead(BIT_CLOCK_PIN) == HIGH) {
      if (digitalRead(FRAME_SYNC_PIN) == HIGH) { sei(); return; }
    }
    delayMicroseconds(QUARTER_BIT_US);
    uint8_t s2 = digitalRead(RX_CLEAN_PIN);

    uint8_t rxBit = (mode == 2) ? s2 : s1;

    if (rxBit != nextPRBSBit(lfsr)) {
      errors++;
    }
  }
  sei(); 

  float ber = (float)errors / (float)FRAME_BITS;

  lcd.setCursor(0, 0);
  if (mode == 0)      lcd.print(F("NRZ-L     "));
  else if (mode == 1) lcd.print(F("Unipol RZ "));
  else if (mode == 2) lcd.print(F("Manchester"));
  else                lcd.print(F("INVALID 11"));

  lcd.print(F(" E:"));
  lcd.print(errors);
  lcd.print(F("    "));

  lcd.setCursor(0, 1);
  lcd.print(F("BER:"));
  lcd.print(ber, 6);
  lcd.print(F(" "));
  lcd.print(BIT_RATE_KBPS);
  lcd.print(F("k "));

  // Logs the metrics to Serial Monitor
  Serial.print(F("Code: "));
  if (mode == 0)      Serial.print(F("NRZ-L      "));
  else if (mode == 1) Serial.print(F("Unipolar RZ"));
  else if (mode == 2) Serial.print(F("Manchester "));
  else                Serial.print(F("INVALID(11)"));

  Serial.print(F(" | Bits: "));
  Serial.print(FRAME_BITS);
  Serial.print(F(" | Errors: "));
  Serial.print(errors);
  Serial.print(F(" | BER: "));
  Serial.println(ber, 6);
}