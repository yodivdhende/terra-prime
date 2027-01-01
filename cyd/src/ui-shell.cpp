#include <Arduino.h>
#include <lvgl.h>
#include <character.h>
#include <connection.h>
#include <power.h>
#include <ui-icons.h>
#include <ui-shell.h>

/** How often the header's readings are refreshed. They move far more slowly than this. */
#define STATUS_REFRESH_MS 2000
#define BATTERY_CRITICAL_PERCENTAGE 20

#define FRAME_BORDER 3
#define HEADER_HEIGHT 28
#define WIFI_BARS 4

static lv_obj_t *appScreen = NULL;

/** The parts of the current header that change under it. NULL when the view has no such part. */
static lv_obj_t *nameLabel = NULL;
static lv_obj_t *wifiBars[WIFI_BARS] = {NULL};
static lv_obj_t *batteryFill = NULL;
static lv_obj_t *batteryLabel = NULL;

static UiView pendingView = NULL;
static int pendingArg = 0;

static UiView backView = NULL;
static int backViewArg = 0;

lv_obj_t *uiBox(lv_obj_t *parent)
{
    lv_obj_t *box = lv_obj_create(parent);
    lv_obj_remove_style_all(box);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_remove_flag(box, LV_OBJ_FLAG_CLICKABLE);
    return box;
}

/** A solid rectangle at a fixed place, for the header's indicators. */
static lv_obj_t *rect(lv_obj_t *parent, int x, int y, int w, int h, lv_color_t color)
{
    lv_obj_t *box = uiBox(parent);
    lv_obj_set_pos(box, x, y);
    lv_obj_set_size(box, w, h);
    lv_obj_set_style_bg_color(box, color, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_MAIN);
    return box;
}

lv_obj_t *uiFill(lv_obj_t *parent)
{
    lv_obj_t *box = uiBox(parent);
    lv_obj_set_width(box, lv_pct(100));
    lv_obj_set_flex_grow(box, 1);
    lv_obj_set_flex_flow(box, LV_FLEX_FLOW_COLUMN);
    return box;
}

lv_obj_t *uiScroll(lv_obj_t *parent)
{
    lv_obj_t *box = uiFill(parent);
    lv_obj_add_flag(box, LV_OBJ_FLAG_SCROLLABLE);
    // A scrollable box has to take touches, or a drag over it goes nowhere.
    lv_obj_add_flag(box, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_scroll_dir(box, LV_DIR_VER);
    lv_obj_set_style_width(box, 6, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_color(box, THEME_ACCENT, LV_PART_SCROLLBAR);
    lv_obj_set_style_bg_opa(box, LV_OPA_COVER, LV_PART_SCROLLBAR);
    return box;
}

lv_obj_t *uiText(lv_obj_t *parent, const char *text, const lv_font_t *font, lv_color_t color)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_width(label, lv_pct(100));
    lv_label_set_long_mode(label, LV_LABEL_LONG_WRAP);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, color, LV_PART_MAIN);
    return label;
}

lv_obj_t *uiIcon(lv_obj_t *parent, const void *source, lv_color_t color)
{
    lv_obj_t *icon = lv_image_create(parent);
    lv_image_set_src(icon, source);
    lv_obj_set_style_image_recolor(icon, color, LV_PART_MAIN);
    lv_obj_set_style_image_recolor_opa(icon, LV_OPA_COVER, LV_PART_MAIN);
    return icon;
}

lv_obj_t *uiBar(lv_obj_t *parent, int value, int height, lv_color_t color)
{
    lv_obj_t *bar = lv_bar_create(parent);
    lv_obj_remove_style_all(bar);
    lv_obj_remove_flag(bar, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_size(bar, lv_pct(100), height);
    lv_bar_set_range(bar, 0, 100);
    lv_bar_set_value(bar, value, LV_ANIM_OFF);
    lv_obj_set_style_bg_color(bar, THEME_TRACK, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(bar, THEME_LINE, LV_PART_MAIN);
    lv_obj_set_style_border_width(bar, 1, LV_PART_MAIN);
    lv_obj_set_style_bg_color(bar, color, LV_PART_INDICATOR);
    lv_obj_set_style_bg_opa(bar, LV_OPA_COVER, LV_PART_INDICATOR);
    return bar;
}

void uiOnTap(lv_obj_t *obj, lv_event_cb_t callback, int userData)
{
    lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(obj, THEME_ACCENT, LV_PART_MAIN | LV_STATE_PRESSED);
    lv_obj_set_style_bg_opa(obj, LV_OPA_50, LV_PART_MAIN | LV_STATE_PRESSED);
    // CLICKED rather than PRESSED: a finger that lands on a row to scroll the list is not a tap.
    lv_obj_add_event_cb(obj, callback, LV_EVENT_CLICKED, (void *)(intptr_t)userData);
}

lv_obj_t *uiButton(lv_obj_t *parent, const char *text, lv_event_cb_t callback, int userData)
{
    lv_obj_t *button = uiBox(parent);
    lv_obj_set_size(button, lv_pct(100), 48);
    lv_obj_set_style_border_color(button, THEME_ACCENT, LV_PART_MAIN);
    lv_obj_set_style_border_width(button, 2, LV_PART_MAIN);

    lv_obj_t *label = lv_label_create(button);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &font_courier_23, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, THEME_TEXT, LV_PART_MAIN);
    lv_obj_center(label);

    uiOnTap(button, callback, userData);
    return button;
}

static void applyStatus()
{
    if (batteryLabel == NULL) return;

    const int level = wifiStrengthLevel();
    for (int i = 0; i < WIFI_BARS; i++)
    {
        // No link at all turns every bar red: grey alone reads as a weak signal.
        const lv_color_t color = level <= 0 ? THEME_LOW : (i < level ? THEME_TEXT : THEME_LINE);
        lv_obj_set_style_bg_color(wifiBars[i], color, LV_PART_MAIN);
    }

    const BatteryReading battery = batteryReading();
    if (battery.metered == false)
    {
        // No sense IC answered: an empty cell and no number rather than an invented one.
        lv_obj_set_width(batteryFill, 0);
        lv_label_set_text(batteryLabel, "--");
    }
    else
    {
        lv_obj_set_width(batteryFill, (19 * battery.percentage) / 100);
        const bool low = !battery.charging && battery.percentage <= BATTERY_CRITICAL_PERCENTAGE;
        lv_obj_set_style_bg_color(batteryFill, low ? THEME_LOW : THEME_ACCENT, LV_PART_MAIN);
        lv_label_set_text_fmt(batteryLabel, "%s%d%%", battery.charging ? "+" : "", battery.percentage);
    }

    // The name can change under the home view, when the live character replaces the stored one.
    if (nameLabel != NULL && strcmp(lv_label_get_text(nameLabel), currentCharacter.name.c_str()) != 0)
    {
        lv_label_set_text(nameLabel, currentCharacter.name.c_str());
    }
}

static void refreshStatus(lv_timer_t *timer)
{
    LV_UNUSED(timer);
    applyStatus();
}

static lv_obj_t *headerRow(lv_obj_t *screen)
{
    lv_obj_t *header = uiBox(screen);
    lv_obj_set_size(header, lv_pct(100), HEADER_HEIGHT + FRAME_BORDER);
    lv_obj_set_style_border_color(header, THEME_TEXT, LV_PART_MAIN);
    lv_obj_set_style_border_width(header, FRAME_BORDER, LV_PART_MAIN);
    lv_obj_set_style_border_side(header, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(header, 8, LV_PART_MAIN);
    lv_obj_set_flex_flow(header, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(header, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(header, 7, LV_PART_MAIN);
    return header;
}

/** WiFi bars, battery cell and percentage, drawn rather than loaded so they can show a level. */
static void addStatus(lv_obj_t *header)
{
    lv_obj_t *wifi = uiBox(header);
    lv_obj_set_size(wifi, 19, 14);
    for (int i = 0; i < WIFI_BARS; i++)
    {
        wifiBars[i] = rect(wifi, i * 5, 10 - i * 3, 4, 4 + i * 3, THEME_LINE);
    }

    lv_obj_t *cell = uiBox(header);
    lv_obj_set_size(cell, 30, 14);
    lv_obj_t *outline = uiBox(cell);
    lv_obj_set_size(outline, 27, 14);
    lv_obj_set_style_border_color(outline, THEME_TEXT, LV_PART_MAIN);
    lv_obj_set_style_border_width(outline, 2, LV_PART_MAIN);
    rect(cell, 27, 4, 3, 6, THEME_TEXT);
    batteryFill = rect(cell, 4, 4, 0, 6, THEME_ACCENT);

    batteryLabel = lv_label_create(header);
    lv_obj_set_style_text_font(batteryLabel, &font_vt323_20, LV_PART_MAIN);
    lv_obj_set_style_text_color(batteryLabel, THEME_TEXT, LV_PART_MAIN);
    applyStatus();
}

/** One line of title, ending in dots rather than pushing the indicators off the panel. */
static lv_obj_t *headerTitle(lv_obj_t *parent, const char *text)
{
    lv_obj_t *label = lv_label_create(parent);
    lv_obj_set_flex_grow(label, 1);
    lv_obj_set_height(label, lv_font_get_line_height(&font_courier_18));
    lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
    lv_label_set_text(label, text);
    lv_obj_set_style_text_font(label, &font_courier_18, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, THEME_TEXT, LV_PART_MAIN);
    return label;
}

void uiHeaderHome(lv_obj_t *screen)
{
    lv_obj_t *header = headerRow(screen);
    nameLabel = headerTitle(header, currentCharacter.name.c_str());
    addStatus(header);
}

static void onBack(lv_event_t *event)
{
    LV_UNUSED(event);
    uiGo(backView, backViewArg);
}

void uiHeader(lv_obj_t *screen, const char *title, UiView back, int backArg)
{
    lv_obj_t *header = headerRow(screen);
    lv_obj_t *left = uiBox(header);
    lv_obj_set_height(left, lv_pct(100));
    lv_obj_set_flex_grow(left, 1);
    lv_obj_set_flex_flow(left, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(left, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(left, 9, LV_PART_MAIN);

    if (back != NULL)
    {
        backView = back;
        backViewArg = backArg;
        uiIcon(left, &icon_back, THEME_ACCENT);
        // The whole left of the header is the target: a chevron alone is too small for a thumb.
        uiOnTap(left, onBack, 0);
    }
    headerTitle(left, title);
    addStatus(header);
}

lv_obj_t *uiBegin()
{
    nameLabel = batteryFill = batteryLabel = NULL;
    lv_obj_clean(appScreen);
    if (lv_screen_active() != appScreen) lv_screen_load(appScreen);
    return appScreen;
}

static void showPending(void *unused)
{
    LV_UNUSED(unused);
    if (pendingView == NULL) return;
    const UiView view = pendingView;
    pendingView = NULL;
    view(pendingArg);
}

void uiGo(UiView view, int arg)
{
    // One navigation at a time: a second tap before the first has been drawn is dropped.
    if (pendingView != NULL) return;
    pendingView = view;
    pendingArg = arg;
    lv_async_call(showPending, NULL);
}

void uiShellStart(UiView view)
{
    appScreen = lv_obj_create(NULL);
    lv_obj_remove_style_all(appScreen);
    lv_obj_remove_flag(appScreen, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(appScreen, THEME_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(appScreen, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_border_color(appScreen, THEME_TEXT, LV_PART_MAIN);
    lv_obj_set_style_border_width(appScreen, FRAME_BORDER, LV_PART_MAIN);
    lv_obj_set_flex_flow(appScreen, LV_FLEX_FLOW_COLUMN);

    view(0);
    lv_timer_create(refreshStatus, STATUS_REFRESH_MS, NULL);
}
