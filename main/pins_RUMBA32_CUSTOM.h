#ifndef PINS_RUMBA32_CUSTOM_H
#define PINS_RUMBA32_CUSTOM_H

#include <Arduino.h>

// --- I2C Bus (PCA9685) ---
#define PIN_I2C_SDA        PB7
#define PIN_I2C_SCL        PB6

// --- UART Bus (ESP32-P4) ---
#define PIN_UART_TX        PA9   // USART1 TX
#define PIN_UART_RX        PA10  // USART1 RX

// --- Safety & Sensors ---
#define PIN_SAFETY_LOOP    PB12  // X_MIN Header
#define PIN_ESTOP          PB13  // X_MAX Header
#define PIN_BLADE          PA1   // HEATER2 - Blade Turn On Relay
#define PIN_START          PC5   // Input for Blade Start (Green Button)

// --- Endstops (NPN Hall - Triggers LOW) ---
// Using the corrected PA-series pins to match your latest wiring
#define PIN_HOME_SENSOR    PA8   // Y_MIN Header
#define PIN_FEED_START     PA11  // Y_MAX Header
#define PIN_FEED_END       PA12  // Z_MIN Header
#define PIN_THICK_START    PA13  // Z_MAX Header
#define PIN_THICK_END      PA14  // E0_DET / Z_MAX Header

// --- BTS7960 Enable Pins (Direct MCU) ---
#define PIN_EN_CARRIAGE_R  PA2   // X_STEP
#define PIN_EN_CARRIAGE_L  PA3   // X_DIR
#define PIN_EN_FEED_R      PA4   // Y_STEP
#define PIN_EN_FEED_L      PA5   // Y_DIR
#define PIN_EN_THICK_R     PA6   // Z_STEP
#define PIN_EN_THICK_L     PA7   // Z_DIR
#define PIN_EN_CONV_R      PB0   // E0_STEP
#define PIN_EN_CONV_L      PB1   // E0_DIR
#define PIN_EN_DEFLECT_R   PB2   // E1_STEP
#define PIN_EN_DEFLECT_L   PB3   // E1_DIR
#define PIN_EN_CHAIN_R     PB4   // E2_STEP
#define PIN_EN_CHAIN_L     PB5   // E2_DIR

// --- PCA9685 Channels (I2C 0x40) ---
#define CH_CARRIAGE_FWD    0
#define CH_CARRIAGE_REV    1
#define CH_FEED_FWD        2
#define CH_FEED_REV        3
#define CH_THICK_FWD       4
#define CH_THICK_REV       5
#define CH_CONV_FWD        6
#define CH_CONV_REV        7
#define CH_DEFLECT_FWD     8
#define CH_DEFLECT_REV     9
#define CH_CHAIN_FWD       10
#define CH_CHAIN_REV       11

#endif // PINS_RUMBA32_CUSTOM_H