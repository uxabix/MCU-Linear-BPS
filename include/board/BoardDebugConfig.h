#pragma once

// Board-level debug LED settings.
// This file is intentionally unrelated to display configuration.

// Master switch for board debug LED logic.
#ifndef BOARD_DEBUG_LED_ENABLE
#define BOARD_DEBUG_LED_ENABLE 0
#endif

// Select WS2812 (single-wire RGB LED) backend.
// 1 = WS2812 on one data pin, 0 = discrete RGB channels.
#ifndef BOARD_DEBUG_LED_USE_WS2812
#define BOARD_DEBUG_LED_USE_WS2812 0
#endif

// WS2812 data pin.
#ifndef BOARD_DEBUG_WS2812_PIN
#define BOARD_DEBUG_WS2812_PIN 23
#endif

// WS2812 global brightness [0..255].
#ifndef BOARD_DEBUG_WS2812_BRIGHTNESS
#define BOARD_DEBUG_WS2812_BRIGHTNESS 20
#endif

// Optional onboard status LED (for RP2040 boards usually GP25).
#ifndef BOARD_DEBUG_STATUS_LED_ENABLE
#define BOARD_DEBUG_STATUS_LED_ENABLE 1
#endif

#ifndef BOARD_DEBUG_STATUS_LED_PIN
#define BOARD_DEBUG_STATUS_LED_PIN 25
#endif

#ifndef BOARD_DEBUG_STATUS_LED_ACTIVE_HIGH
#define BOARD_DEBUG_STATUS_LED_ACTIVE_HIGH 1
#endif

// LED polarity: 1 for active-high, 0 for active-low.
#ifndef BOARD_DEBUG_LED_ACTIVE_HIGH
#define BOARD_DEBUG_LED_ACTIVE_HIGH 1
#endif

// Set RGB pin numbers for your board.
// Use 0xFF for channels that are not connected.
#ifndef BOARD_DEBUG_LED_PIN_R
#define BOARD_DEBUG_LED_PIN_R 0xFF
#endif

#ifndef BOARD_DEBUG_LED_PIN_G
#define BOARD_DEBUG_LED_PIN_G 0xFF
#endif

#ifndef BOARD_DEBUG_LED_PIN_B
#define BOARD_DEBUG_LED_PIN_B 0xFF
#endif

