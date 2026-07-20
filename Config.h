#ifndef CONFIG_H
#define CONFIG_H

#define BUZZER_PIN 13

// Native Working I2C Pins (Display & RTC)
#define I2C_SDA 21
#define I2C_SCL 22

// RFID VSPI Pin Map (CS moved safely to GPIO 4)
#define RFID_SS   4  
#define RFID_RST  2
#define RFID_SCK  18
#define RFID_MISO 19
#define RFID_MOSI 23

// Safe SD Card HSPI Pin Map (Bypasses boot strap pins)
#define SD_CS_PIN 15
#define SD_SCK    14
#define SD_MISO   27  
#define SD_MOSI   26  

#endif