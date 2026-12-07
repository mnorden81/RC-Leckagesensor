/*
 * board_config.h - Pins RC-Leckagesensor (Autor: PiperPilot)
 *
 * Eine Firmware fuer zwei Boards, die Wahl trifft der Compiler:
 *   "ESP32C3 Dev Module" -> ESP32-C3 SuperMini
 *   "ESP32S3 Dev Module" -> ESP32-S3-Zero
 * Arduino IDE: USB CDC On Boot = Enabled (Konsole ueber USB, UART0 = CRSF).
 *
 * Fuehler-Schaltung je Fuehler (siehe docs/index.html):
 *   Takt-GPIO -- 100k -- Knoten -- (1k) -- Mess-GPIO (ADC)
 *                         Knoten -- 100 nF -- GND
 *                         Knoten -- Fuehler A,  Fuehler B -- GND
 * Mess-GPIOs liegen auf ADC1 (ADC2 ist bei eingeschaltetem WLAN gesperrt).
 */
#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include <Arduino.h>

#if !ARDUINO_USB_CDC_ON_BOOT
  #error "Bitte 'USB CDC On Boot: Enabled' einstellen - UART0 wird fuer CRSF gebraucht"
#endif

#if defined(CONFIG_IDF_TARGET_ESP32C3)
  #define BOARD_NAME "C3"
  // CRSF zum Empfaenger / Router (UART0)
  #define CRSF_SERIAL Serial0
  static constexpr uint8_t CRSF_RX = 20;
  static constexpr uint8_t CRSF_TX = 21;
  // Fuehler 1 und 2 (Mess = ADC1, Takt = Ausgang)
  static constexpr uint8_t SENS_MESS[2] = {3, 1};
  static constexpr uint8_t SENS_TAKT[2] = {4, 0};
  // Alarmausgang (HIGH = Alarm, z. B. Transistor fuer Summer/Lampe)
  static constexpr uint8_t ALARM_PIN = 5;
  // BOOT-Taste: 2 s halten = WLAN an/aus
  static constexpr uint8_t BOOT_BTN_PIN = 9;
  // SuperMini: einfache blaue LED an GPIO8, leuchtet bei LOW
  static constexpr int  LED_PIN = 8;
  #define LED_WS2812 0
  static constexpr bool LED_ACTIVE_HIGH = false;
  static constexpr uint8_t LED_BRIGHTNESS = 40;
  #define LED_RGB_DEFAULT false

#elif defined(CONFIG_IDF_TARGET_ESP32S3)
  #define BOARD_NAME "S3"
  #define CRSF_SERIAL Serial0
  static constexpr uint8_t CRSF_RX = 44;
  static constexpr uint8_t CRSF_TX = 43;
  static constexpr uint8_t SENS_MESS[2] = {9, 7};
  static constexpr uint8_t SENS_TAKT[2] = {10, 8};
  static constexpr uint8_t ALARM_PIN = 5;
  static constexpr uint8_t BOOT_BTN_PIN = 0;
  // S3-Zero: RGB-LED (WS2812) an GPIO21, Farbfolge RGB
  static constexpr int  LED_PIN = 21;
  #define LED_WS2812 1
  static constexpr bool LED_ACTIVE_HIGH = true;
  static constexpr uint8_t LED_BRIGHTNESS = 40;
  #define LED_RGB_DEFAULT true

#else
  #error "Bitte 'ESP32C3 Dev Module' oder 'ESP32S3 Dev Module' waehlen"
#endif

#endif
