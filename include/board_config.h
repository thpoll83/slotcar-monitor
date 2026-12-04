// Pin map of the Guition JC3248W535 (sold by diymore as "ESP32-S3 3.5 inch").
// ESP32-S3-WROOM-1 N16R8, 3.5" IPS 320x480, AXS15231B display over QSPI with
// in-cell capacitive touch on I2C. Source: vendor schematic V1.0.
#pragma once

// ---- display (QSPI) --------------------------------------------------------
#define LCD_PIN_CS 45
#define LCD_PIN_SCK 47
#define LCD_PIN_D0 21
#define LCD_PIN_D1 48
#define LCD_PIN_D2 40
#define LCD_PIN_D3 39
#define LCD_PIN_BL 1
#define LCD_QSPI_HZ 40000000
// 1 = landscape with the USB socket on the right, 3 = turned by 180 degrees.
#define BOARD_ROTATION 1

// ---- touch (I2C, address 0x3B) ---------------------------------------------
#define TOUCH_PIN_SDA 4
#define TOUCH_PIN_SCL 8
#define TOUCH_I2C_ADDR 0x3B
// Raw range that the panel reports at the glass edges (portrait orientation).
#define TOUCH_X_MIN 12
#define TOUCH_X_MAX 310
#define TOUCH_Y_MIN 14
#define TOUCH_Y_MAX 461

// ---- Control Unit link -----------------------------------------------------
// Connector P3 (JST 1.25 mm, 4 pins): 1 GND, 2 3.3V, 3 IO17, 4 IO18.
// IO18 <- CU TX through a 10k/20k divider (5 V -> 3.3 V). IO17 -> CU RX.
#define CU_PIN_RX 18
#define CU_PIN_TX 17

// ---- network ---------------------------------------------------------------
#define NET_HOSTNAME "slotcar"            // http://slotcar.local
#define NET_AP_SSID "SlotcarMonitor"      // access point when no Wi-Fi is set up
#define NET_AP_PASSWORD ""                // "" = open, otherwise 8+ characters
// Password for firmware updates over Wi-Fi (browser page /update, user "admin",
// and "pio run -e ota"). The build takes it from ota_password.txt, which the
// installer script writes. Empty = the firmware accepts no updates over Wi-Fi.
#ifndef OTA_PASSWORD
#define OTA_PASSWORD ""
#endif
#define OTA_USER "admin"
