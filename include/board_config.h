// Pin map of the display board and of the Control Unit link.
//
// NOT YET VERIFIED against the diymore 3.5" ESP32-S3 board. The values below
// are placeholders for a 320x480 ST7796 SPI panel with FT6336 capacitive
// touch. Check them against the board's silk screen / schematic first.
#pragma once

// ---- display ---------------------------------------------------------------
// Panel driver: 1 = ST7796, 2 = ILI9488
#define BOARD_PANEL 1
// Bus: 1 = SPI, 2 = 8-bit parallel (8080)
#define BOARD_BUS 1
#define BOARD_ROTATION 1          // 1 or 3 = landscape
#define BOARD_INVERT_COLORS 0     // set 1 if colours look inverted (common on IPS panels)
#define BOARD_BGR_ORDER 0         // set 1 if red and blue are swapped

#define LCD_PIN_CS 10
#define LCD_PIN_DC 9              // "RS" on parallel boards
#define LCD_PIN_RST -1            // -1 = tied to the board reset
#define LCD_PIN_BL 46             // backlight, -1 = always on

// SPI bus (BOARD_BUS == 1)
#define LCD_PIN_SCLK 12
#define LCD_PIN_MOSI 11
#define LCD_PIN_MISO 13
#define LCD_SPI_HZ 40000000

// Parallel bus (BOARD_BUS == 2)
#define LCD_PIN_WR 35
#define LCD_PIN_RD -1
#define LCD_PIN_D0 47
#define LCD_PIN_D1 21
#define LCD_PIN_D2 14
#define LCD_PIN_D3 13
#define LCD_PIN_D4 12
#define LCD_PIN_D5 11
#define LCD_PIN_D6 10
#define LCD_PIN_D7 9

// ---- touch -----------------------------------------------------------------
// 0 = none, 1 = FT6336/FT5x06 (I2C), 2 = GT911 (I2C), 3 = XPT2046 (SPI, resistive)
#define BOARD_TOUCH 1
#define TOUCH_PIN_SDA 6
#define TOUCH_PIN_SCL 5
#define TOUCH_PIN_INT -1
#define TOUCH_PIN_RST -1
#define TOUCH_PIN_CS 15           // XPT2046 only; it shares the LCD SPI pins
#define TOUCH_ROTATION_OFFSET 0   // 0..7, change if touches land mirrored or rotated

// ---- Control Unit link -----------------------------------------------------
// ESP RX <- CU TX through a 10k/20k divider (5 V -> 3.3 V). ESP TX -> CU RX.
#define CU_PIN_RX 18
#define CU_PIN_TX 17

// ---- network ---------------------------------------------------------------
#define NET_HOSTNAME "slotcar"            // http://slotcar.local
#define NET_AP_SSID "SlotcarMonitor"      // access point when no Wi-Fi is set up
#define NET_AP_PASSWORD ""                // "" = open, otherwise 8+ characters
#define OTA_PASSWORD ""                   // "" = no password for updates
