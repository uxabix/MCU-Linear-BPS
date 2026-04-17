#pragma once

// Dynamic UI redraw strategy:
// 1 - redraw only changed text lines (dirty-line mode).
// 0 - redraw full dynamic panel area on each UI update.
#ifndef APP_UI_ENABLE_DIRTY_LINE_REDRAW
#define APP_UI_ENABLE_DIRTY_LINE_REDRAW 1
#endif
