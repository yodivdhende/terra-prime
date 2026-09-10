#ifndef UI_THEME
#define UI_THEME

/**
 * Palette and fonts of the handheld's screens. The design is drawn at 960x720, three times the
 * panel, so every size in the `ui-*.cpp` screens is the design's divided by three.
 */

#include <lvgl.h>

#define THEME_BG lv_color_hex(0x000000)
#define THEME_TEXT lv_color_hex(0xFFFFFF)
#define THEME_BODY lv_color_hex(0xDDDDDD)
#define THEME_DIM lv_color_hex(0xAAAAAA)
#define THEME_LINE lv_color_hex(0x555555)
#define THEME_TRACK lv_color_hex(0x1A1A1A)
#define THEME_ACCENT lv_color_hex(0x00CC00)
#define THEME_LOW lv_color_hex(0xCC4444)
#define THEME_ERROR lv_color_hex(0xE06060)

/** Courier Prime Bold for names and buttons, VT323 for readouts and body text. */
LV_FONT_DECLARE(font_courier_18);
LV_FONT_DECLARE(font_courier_23);
LV_FONT_DECLARE(font_courier_35);
LV_FONT_DECLARE(font_vt323_20);
LV_FONT_DECLARE(font_vt323_22);

#endif
