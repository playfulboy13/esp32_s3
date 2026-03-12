#ifndef CONFIG_H
#define CONFIG_H

// WiFi AP Configuration
#define AP_SSID "ESP32-Setup"
#define AP_PASSWORD "12345678"

// Network Configuration
#define WEB_SERVER_PORT 80
#define WIFI_CONNECT_TIMEOUT 15000  // 15 seconds

 #//Preferences (NVS) Configuration
#define PREF_NAMESPACE "wifi_config"
#define PREF_SSID "ssid"
#define PREF_PASSWORD "password"

// GPIO Configuration
//#define LED_PIN 7
//#define BUTTON_PIN 8

// Button Configuration
#define BUTTON_HOLD_TIME 5000  // 5 seconds to enter config mode

// LED Blink Patterns (milliseconds)
#define LED_BLINK_CONFIG 2000    // Fast blink in config mode (0.5s)
#define LED_BLINK_CONNECTED 1000 // Slow blink when connected (1s on, 1s off)

uint16_t D100_value = 0;  
#define D100_ADDRESS 100         // Địa chỉ thanh ghi D100 (thực tế là 100, không cần offset)
#define D17_ADDRESS 17          // Địa chỉ thanh ghi D17 (thực tế là 17, không cần offset)
#define M0_ADDRESS 0 

#endif