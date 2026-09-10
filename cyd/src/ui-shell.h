#ifndef UI_SHELL
#define UI_SHELL

/**
 * What every screen shares: the white frame, the header and the way from one view to the next.
 *
 * A view is a function that fills an empty screen. There is one LVGL screen for all of them, wiped
 * and refilled on every navigation, so only the view being looked at is held in memory.
 */

#include <lvgl.h>
#include <ui-theme.h>

/** `arg` is whatever the view was navigated to with, e.g. which row was tapped. */
typedef void (*UiView)(int arg);

/** Create the shared screen and show `view`. Call once, after LVGL has a display. */
void uiShellStart(UiView view);

/** Show `view`. Takes effect after the current event, so it is safe to call from a tap. */
void uiGo(UiView view, int arg = 0);

/** Wipe the screen for a new view and return it: a column with no header yet. */
lv_obj_t *uiBegin();

/** The home header: the character's name, WiFi and battery. */
void uiHeaderHome(lv_obj_t *screen);

/** A titled header. With `back` set, tapping the title goes there. */
void uiHeader(lv_obj_t *screen, const char *title, UiView back, int backArg = 0);

/** A box with no styling of its own. */
lv_obj_t *uiBox(lv_obj_t *parent);

/** A flex column taking whatever height is left under `parent`'s other children. */
lv_obj_t *uiFill(lv_obj_t *parent);

/** A `uiFill()` that scrolls, with the design's green scrollbar. */
lv_obj_t *uiScroll(lv_obj_t *parent);

/** A label that wraps at the width of its parent. */
lv_obj_t *uiText(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color);

/** An A8 icon tinted with `color`. */
lv_obj_t *uiIcon(lv_obj_t *parent, const void *source, lv_color_t color);

/** A level bar on the dark track, `value` out of 100. */
lv_obj_t *uiBar(lv_obj_t *parent, int value, int height, lv_color_t color);

/** Make `obj` a button: it lights up while held and calls `callback` on a tap. */
void uiOnTap(lv_obj_t *obj, lv_event_cb_t callback, int userData);

/** A centred-label button. */
lv_obj_t *uiButton(lv_obj_t *parent, const char *text, lv_event_cb_t callback, int userData);

#endif
