#include <SPI.h>

// PINOUT DEFINTIONS
// ARDUINO SPI HARDWARE USES: MOSI=D11, MISO=D12, CLK=D13
const int CS1_PIN = 7;    // LCD CHIP SELECT  (ACTIVE LOW)
const int A0_PIN = 8;     // A0 (LOW = INSTRUCTION, HIGH = IMAGE)
const int BKL_PIN = 9;    // BACKLIGHT (LOW = OFF, HIGH = ON)
const int RST_PIN = 10;   // RESET (ACTIVE LOW)

// DISPLAY IMAGE ARRAY
uint32_t new_image[8][33];
long last_change;
uint32_t margin;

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
void BuildKevinImage(uint8_t padding)
{
  // Limit padding so 15 data words always fit inside 33 cells
  if (padding > 18) {
    padding = 18;
  }

  // Kevin Source Data: 8 pages, 15 words each
  static const uint32_t source[8][15] = {
    {
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00010307,
      0x07030301, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
    },
    {
      0x00000000, 0x00000001, 0x03070606, 0x06060E3E, 0xF2E08000,
      0x000080C0, 0xE070381C, 0x0F070100, 0x00000000, 0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
    },
    {
      0x00000000, 0x000000FE, 0xFF330100, 0x00000000, 0x00000000,
      0x00000000, 0x00010302, 0x02C2F27E, 0x3E7EFCC0, 0xC0E07038,
      0x1C0E0703, 0x01010000, 0x00000000, 0x00000000, 0x00000000
    },
    {
      0x00000000, 0x00000000, 0xC3F73E18, 0x18080808, 0x08080818,
      0x10101010, 0x101090F0, 0x00000000, 0x01010101, 0x0303070F,
      0x112020E0, 0xF1FEC0C0, 0xC0C0C0C0, 0xC0E07F1F, 0x00000000
    },
    {
      0x00000000, 0x00033FFC, 0xC0000000, 0x00000000, 0x00000000,
      0x00000000, 0x00000000, 0x00000080, 0x80808080, 0x80808080,
      0x80808080, 0x00000000, 0x00000808, 0x0C1EFBF1, 0x00000000
    },
    {
      0x000F1F30, 0x60E0F80E, 0x03000070, 0xF8C8C870, 0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
      0x00000000, 0x00000010, 0x10180808, 0x183CFCC6, 0x03010000
    },
    {
      0x0F1FB0F0, 0x604040C0, 0x80010101, 0x03030306, 0x06060C0C,
      0x0C0C0C0C, 0x0C0C0C0C, 0x0C181818, 0x18183030, 0x30606060,
      0x60303030, 0x30303018, 0x18181818, 0x18181838, 0xF0C00000
    },
    {
      0x00C0C060, 0x606060C0, 0xC0808080, 0x00000000, 0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000,
      0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000
    }
  };

  // Empty all pages
  for (int page = 0; page < 8; page++) {
    for (int i = 0; i < 33; i++) {
      new_image[page][i] = 0x00000000;
    }
  }
  
  // Copy Kevin (15-word pages) into image after padding
  for (int page = 0; page < 8; page++) {
    for (int i = 0; i < 15; i++) {
      new_image[page][padding + i] = source[page][i];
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
  last_change = millis();
  margin = 0;
  
  delay(500);   // SHORT PAUSE TO ASSERT RESET

  RST_Assert(false);    // DESSERT RESET FLAG
  BKL_Assert(true);     // BACKLIGHT ON 
  lcd_write_setup_instruction();

  delay(500);   // SHORT PAUSE TO ENABLE DISPLAY DRIVER
}


// BACKGROUND LOOP PROCESS
void loop() {
  unsigned long now = millis();

  if(now - last_change >= 600UL) {
    if(margin >= 18) {
      margin = 0;
    } else {
      margin = margin + 1;
    }
    last_change = now;
  }

  BuildKevinImage(margin);
  
  lcd_write_image();
  lcd_write_setup_instruction();
  delay(80);
}
