#pragma once

// Enables startup I2C bus scan in demo application.
// 0 - disabled, 1 - enabled.
#ifndef DIAGNOSTICS_I2C_SCANNER_ENABLE
#define DIAGNOSTICS_I2C_SCANNER_ENABLE 1
#endif

// Delay after displaying scan results (milliseconds).
#ifndef DIAGNOSTICS_I2C_SCANNER_SCREEN_HOLD_MS
#define DIAGNOSTICS_I2C_SCANNER_SCREEN_HOLD_MS 1600
#endif
