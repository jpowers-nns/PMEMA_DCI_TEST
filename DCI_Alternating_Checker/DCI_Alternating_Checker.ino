#include <SPI.h>

// PINOUT DEFINTIONS
// ARDUINO SPI HARDWARE USES: MOSI=D11, MISO=D12, CLK=D13
const int CS1_PIN = 7;    // LCD CHIP SELECT  (ACTIVE LOW)
const int A0_PIN = 8;     // A0 (LOW = INSTRUCTION, HIGH = IMAGE)
const int BKL_PIN = 9;    // BACKLIGHT (LOW = OFF, HIGH = ON)
const int RST_PIN = 10;   // RESET (ACTIVE LOW)

// DISPLAY IMAGE ARRAY
uint32_t new_image[8][33];
bool alt_pattern;
long last_change;

// PIN ASSERT DRIVERS
void CS1_Assert(bool active) {
    digitalWrite(CS1_PIN, active ? LOW : HIGH);   // ACTIVE LOW
}

void A0_Assert(bool active) {
  digitalWrite(A0_PIN, active ? HIGH : LOW);      // LOW = INSTRUCTION, HIGH = IMAGE
}

void BKL_Assert(bool active) {
    digitalWrite(BKL_PIN, active ? HIGH : LOW);   // LOW = OFF, HIGH = ON
}

void RST_Assert(bool active) {
    digitalWrite(RST_PIN, active ? LOW : HIGH);   // ACTIVE LOW
}


// LCD INSTRUCTION WRITE
void lcd_write_setup_instruction() {
  A0_Assert(false);         // INSTRUCTION WRITE
  CS1_Assert(true);         // ASSERT CS1
  delayMicroseconds(900);   // PRE-TRANSMISSION DELAY

  SPI.transfer(0x2F);     // Power On
  SPI.transfer(0xA2);     // LCD BIAS 1/9
  SPI.transfer(0xA4);     // Entire Display On "Normal"
  SPI.transfer(0xAF);     // Display On
  SPI.transfer(0xE7);     // Driver On
  SPI.transfer(0x81);     // Assert EVR Mode
  SPI.transfer(0x10);     // Set EVR Register (Exits EVR Mode)
  SPI.transfer(0xA0);     // Segment Direction "Normal"
  SPI.transfer(0xC8);     // Common Driver "Inverse"
  SPI.transfer(0xA6);     // Display Inverse "Normal" (not inverse)

  delayMicroseconds(500);   // POST-TRANSMISSION DELAY
  CS1_Assert(false);        // DESSERT CS1
}



// LCD IMAGE WRITE
void lcd_write_page_address(uint8_t page_index) {
  A0_Assert(false);         // INSTRUCTION WRITE
  CS1_Assert(true);         // ASSERT CS1
  delayMicroseconds(1000);   // PRE-TRANSMISSION DELAY

  SPI.transfer(0x40);                 // Intial Display Line Reset
  SPI.transfer(0xB0 | page_index);    // Page Address
  SPI.transfer(0x10);                 // Column Address High Reset
  SPI.transfer(0x04);                 // Column Address Low Reset

  delayMicroseconds(800);   // POST-TRANSMISSION DELAY
  CS1_Assert(false);        // DESSERT CS1
}


void lcd_write_page_data(const uint32_t pageData[33], uint8_t batch) {
  A0_Assert(true);          // IMAGE DATA WRITE
  CS1_Assert(true);         // ASSERT CS1
  delayMicroseconds(1000);  // PRE-TRANSMISSION DELAY

  uint8_t start = batch * 11;
  for (uint8_t i = start; i < start + 11; i++) {
    uint32_t data = pageData[i];

    SPI.transfer((uint8_t)(data >> 24));
    SPI.transfer((uint8_t)(data >> 16));
    SPI.transfer((uint8_t)(data >> 8));
    SPI.transfer((uint8_t)data);
  }

  delayMicroseconds(250);   // POST-TRANSMISSION DELAY
  CS1_Assert(false);        // DESSERT CS1
}


void lcd_write_image() {
  // for each page (8 total)
  for (uint8_t page = 0; page < 8; page++) {
    lcd_write_page_address(page);
    delay(8);
    for (uint8_t batch = 0; batch < 3; batch++) {
      lcd_write_page_data(new_image[page], batch);
      delay(5);
    }
  }
}



// IMAGE GENERATION
void load_checker_pattern() {
  for (int p = 0; p < 8; p++) {
    for (int i = 0; i < 33; i++) {
      if (i % 2 == 0) {
        new_image[p][i] = 0xF0F0F0F0;
      } else {
        new_image[p][i] = 0x0F0F0F0F;
      }
    }
  }
}


void load_checker_pattern_alt() {
  for (int p = 0; p < 8; p++) {
    for (int i = 0; i < 33; i++) {
      if (i % 2 == 0) {
        new_image[p][i] = 0x0F0F0F0F;
      } else {
        new_image[p][i] = 0xF0F0F0F0;
      }
    }
  }
}



// INITIAL PROGRAM SETUP
void setup() {
  // DISCRETE OUTPUT PINS
  pinMode(CS1_PIN, OUTPUT);
  pinMode(A0_PIN, OUTPUT);
  pinMode(BKL_PIN, OUTPUT);
  pinMode(RST_PIN, OUTPUT);

  CS1_Assert(false);    // DESSERT CS1
  A0_Assert(false);     // DESSERT A0 (INSTRUCTION MODE)
  BKL_Assert(false);    // BACKLIGHT OFF
  RST_Assert(true);     // ASSERT RESET FLAG

  // CONFIGURE SPI HARDWARE
  SPI.begin();
  SPI.beginTransaction(SPISettings(
    250000,    // clock in bps
    MSBFIRST,   // Bit order
    SPI_MODE3   // Clock polarity/phase
  ));

  // initiate pattern
  alt_pattern = false;
  last_change = millis();
  
  delay(500);   // SHORT PAUSE TO ASSERT RESET

  RST_Assert(false);    // DESSERT RESET FLAG
  BKL_Assert(true);     // BACKLIGHT ON 
  lcd_write_setup_instruction();

  delay(500);   // SHORT PAUSE TO ENABLE DISPLAY DRIVER
}


// BACKGROUND LOOP PROCESS
void loop() {
  unsigned long now = millis();

  if(now - last_change >= 2000UL) {
    alt_pattern = !alt_pattern;
    last_change = now;
  }

  if (alt_pattern) {
    load_checker_pattern_alt();
  } else {
    load_checker_pattern();
  }
  
  lcd_write_image();
  lcd_write_setup_instruction();
  delay(80);
}
