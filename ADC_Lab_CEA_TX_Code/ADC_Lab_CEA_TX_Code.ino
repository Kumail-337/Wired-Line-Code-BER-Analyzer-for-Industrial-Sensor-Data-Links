/*
- ========================================================
-              ARDUINO TRANSMITTER(TX) CODE    
- =========================================================
 */

#define BIT_RATE_KBPS   10        // Test Bit Rate
#define FRAME_BITS      10000UL   // Payload bits per test frame

#define TX_DATA_PIN     2         // Pin D2 
#define BIT_CLOCK_PIN   3         // Pin D3 
#define FRAME_SYNC_PIN  4         // Pin D4 

const uint16_t BIT_PERIOD_US = 1000 / BIT_RATE_KBPS;  // 100 us at 10 kbps
const uint16_t HALF_BIT_US   = BIT_PERIOD_US / 2;     // 50 us at 10 kbps
const uint16_t PRBS_SEED     = 0xACE1 & 0x7FFF;       // 15-bit non-zero LFSR seed

uint8_t nextPRBSBit(uint16_t &state) {
  uint8_t outBit  = state & 0x01;
  uint16_t newBit = ((state >> 0) ^ (state >> 1)) & 0x01;
  state = (state >> 1) | (newBit << 14);
  return outBit;
}

void setup() {
  pinMode(TX_DATA_PIN, OUTPUT);
  pinMode(BIT_CLOCK_PIN, OUTPUT);
  pinMode(FRAME_SYNC_PIN, OUTPUT);

  digitalWrite(TX_DATA_PIN, LOW);
  digitalWrite(BIT_CLOCK_PIN, LOW);
  digitalWrite(FRAME_SYNC_PIN, LOW);
  delay(500);  
}

void loop() {
  uint16_t lfsr = PRBS_SEED;

  digitalWrite(FRAME_SYNC_PIN, HIGH);
  delayMicroseconds(BIT_PERIOD_US * 2);
  digitalWrite(FRAME_SYNC_PIN, LOW);
  delayMicroseconds(BIT_PERIOD_US * 2);

  for (uint32_t i = 0; i < FRAME_BITS; i++) {
    uint8_t txBit = nextPRBSBit(lfsr);

    digitalWrite(TX_DATA_PIN, txBit ? HIGH : LOW);
    digitalWrite(BIT_CLOCK_PIN, HIGH);
    delayMicroseconds(HALF_BIT_US);

    digitalWrite(BIT_CLOCK_PIN, LOW);
    delayMicroseconds(HALF_BIT_US);
  }

  digitalWrite(TX_DATA_PIN, LOW);
  digitalWrite(BIT_CLOCK_PIN, LOW);
  digitalWrite(FRAME_SYNC_PIN, LOW);
  delay(750);
}