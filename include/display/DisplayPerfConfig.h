#pragma once

// Fast text rendering for DisplayFacade:
// 1 - uses per-character pixel block transfer for size=1.
// 0 - keeps legacy per-pixel rendering path.
#ifndef DISPLAY_FACADE_ENABLE_FAST_TEXT
#define DISPLAY_FACADE_ENABLE_FAST_TEXT 1
#endif
