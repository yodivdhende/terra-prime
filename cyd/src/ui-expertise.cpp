#include <Arduino.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include <api.h>
#include <character.h>
#include <ui-shell.h>
#include <ui-views.h>

/**
 * Expertise, in two levels: a tile per group, then the expertise inside one group. Levels are drawn
 * as bars, never as numbers. A group's bar is the mean of the character's expertise in it.
 *
 * `api/my/expertise` is read every time Expertise is opened from home, so a value an admin changes
 * mid-event shows up on the next visit and the copy on the SD card that `api.cpp` falls back to
 * offline stays current. Moving between the two levels redraws what was read.
 *
 * The server sends this device no icons: they are SVG documents, which LVGL cannot draw. They come
 * off the SD card instead, pre-rasterized by the site's icon-pack export (`manage/expertise`), as
 * A8 masks tinted with the group's colour. `A:` is LVGL's stdio driver, rooted at `/sd/`. A missing
 * file draws nothing and keeps its space.
 */

/** Expertise values share the 0-100 scale the site's point-cost table is defined over. */
#define EXPERTISE_MAX 100

/** Matches `ICON_SIZE` in the site's `icon-export.ts`: the pack is rasterized at exactly this. */
#define ICON_SIZE 24

/** Rows of this height before the list scrolls; fewer share the space between them. */
#define ROW_MIN_HEIGHT 46

/** Rows arrive sorted by group, so a group is a run of entries with one name. */
static JsonDocument document;
/** Why there is nothing to draw, or NULL when there is. */
static const char *problem = NULL;

/** `#rrggbb` from the API, or the accent when the group has no colour set. */
static lv_color_t parseColor(const char *hex)
{
    if (hex == NULL || strlen(hex) != 7 || hex[0] != '#') return THEME_ACCENT;
    char *end = NULL;
    const long value = strtol(hex + 1, &end, 16);
    if (end == NULL || *end != '\0') return THEME_ACCENT;
    return lv_color_hex((uint32_t)value);
}

static void addSdIcon(lv_obj_t *parent, const char *folder, int id, int size, lv_color_t color)
{
    char path[48];
    lv_snprintf(path, sizeof(path), "A:icons/%s/%d.bin", folder, id);
    lv_obj_t *icon = uiIcon(parent, path, color);
    lv_obj_set_size(icon, size, size);
    lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_STRETCH);
}

static void load()
{
    problem = NULL;
    document.clear();

    // The version this device believes it is: a stored body for any other character is not used.
    const ApiResult result = apiGet("my/expertise", currentCharacter.versionId);
    if (result.body == "") {
        problem = "No connection, and nothing stored yet.";
        return;
    }

    const DeserializationError error = deserializeJson(document, result.body);
    if (error) {
        Serial.print("expertise: JSON error ");
        Serial.println(error.c_str());
        problem = "Could not read your expertise.";
        return;
    }

    if (document["expertise"].as<JsonArray>().size() == 0) problem = "No expertise on record.";
}

/** How many entries from `first` on share its group, and their mean value. */
static int groupSize(int first, int *mean)
{
    JsonArray entries = document["expertise"].as<JsonArray>();
    const int group = entries[first]["group"] | 0;
    int count = 0;
    long total = 0;
    for (int i = first; i < (int)entries.size() && (entries[i]["group"] | 0) == group; i++) {
        total += entries[i]["value"] | 0;
        count++;
    }
    if (mean != NULL) *mean = count == 0 ? 0 : (int)(total / count);
    return count;
}

static void viewGroup(int first);

static void onGroup(lv_event_t *event)
{
    uiGo(viewGroup, (int)(intptr_t)lv_event_get_user_data(event));
}

/** The banner of the group, then a row per expertise. `first` is the group's first entry. */
static void viewGroup(int first)
{
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Expertise", uiViewExpertise);

    JsonArray entries = document["expertise"].as<JsonArray>();
    JsonObject head = entries[first];
    const lv_color_t color = parseColor(head["groupColor"]);
    int mean = 0;
    const int count = groupSize(first, &mean);

    lv_obj_t *banner = uiBox(screen);
    lv_obj_set_size(banner, lv_pct(100), 56);
    lv_obj_set_style_border_color(banner, color, LV_PART_MAIN);
    lv_obj_set_style_border_width(banner, 2, LV_PART_MAIN);
    lv_obj_set_style_border_side(banner, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(banner, 9, LV_PART_MAIN);
    lv_obj_set_flex_flow(banner, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(banner, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(banner, 10, LV_PART_MAIN);
    addSdIcon(banner, "expertise-groups", head["group"] | 0, 32, color);

    lv_obj_t *title = uiBox(banner);
    lv_obj_set_height(title, LV_SIZE_CONTENT);
    lv_obj_set_flex_grow(title, 1);
    lv_obj_set_flex_flow(title, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(title, 3, LV_PART_MAIN);
    lv_obj_t *name = uiText(title, head["groupName"] | "?", &font_courier_18, color);
    lv_obj_set_height(name, lv_font_get_line_height(&font_courier_18));
    lv_label_set_long_mode(name, LV_LABEL_LONG_DOT);
    uiBar(title, mean, 12, color);

    lv_obj_t *list = uiScroll(screen);
    for (int i = first; i < first + count; i++) {
        JsonObject entry = entries[i];
        lv_obj_t *row = uiBox(list);
        lv_obj_set_width(row, lv_pct(100));
        lv_obj_set_flex_grow(row, 1);
        lv_obj_set_style_min_height(row, ROW_MIN_HEIGHT, LV_PART_MAIN);
        lv_obj_set_style_border_color(row, THEME_LINE, LV_PART_MAIN);
        lv_obj_set_style_border_width(row, i == first + count - 1 ? 0 : 1, LV_PART_MAIN);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
        lv_obj_set_style_pad_hor(row, 9, LV_PART_MAIN);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 10, LV_PART_MAIN);
        addSdIcon(row, "expertise", entry["id"] | 0, ICON_SIZE, color);

        lv_obj_t *body = uiBox(row);
        lv_obj_set_height(body, LV_SIZE_CONTENT);
        lv_obj_set_flex_grow(body, 1);
        lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(body, 3, LV_PART_MAIN);
        lv_obj_t *label = uiText(body, entry["name"] | "?", &font_courier_18, THEME_TEXT);
        lv_obj_set_height(label, lv_font_get_line_height(&font_courier_18));
        lv_label_set_long_mode(label, LV_LABEL_LONG_DOT);
        uiBar(body, min(entry["value"] | 0, EXPERTISE_MAX), 7, color);
    }
}

void uiViewExpertise(int refresh)
{
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Expertise", uiViewHome);

    if (refresh) {
        // The request blocks, so put the header and a note on the panel before making it.
        lv_obj_t *wait = uiText(screen, "Loading...", &font_vt323_20, THEME_DIM);
        lv_obj_set_style_pad_all(wait, 9, LV_PART_MAIN);
        lv_refr_now(NULL);
        load();
        lv_obj_delete(wait);
    }

    lv_obj_t *grid = uiScroll(screen);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(grid, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_gap(grid, 6, LV_PART_MAIN);

    if (problem != NULL) {
        uiText(grid, problem, &font_vt323_20, THEME_BODY);
        return;
    }

    JsonArray entries = document["expertise"].as<JsonArray>();
    int mean = 0;
    for (int first = 0; first < (int)entries.size(); first += groupSize(first, NULL)) {
        groupSize(first, &mean);
        JsonObject head = entries[first];
        const lv_color_t color = parseColor(head["groupColor"]);

        lv_obj_t *tile = uiBox(grid);
        lv_obj_set_size(tile, 148, 92);
        lv_obj_set_style_border_color(tile, color, LV_PART_MAIN);
        lv_obj_set_style_border_width(tile, 2, LV_PART_MAIN);
        lv_obj_set_style_pad_hor(tile, 5, LV_PART_MAIN); // "Information" needs the width
        lv_obj_set_style_pad_ver(tile, 5, LV_PART_MAIN);

        addSdIcon(tile, "expertise-groups", head["group"] | 0, 36, color);

        lv_obj_t *level = uiBar(tile, mean, 10, color);
        lv_obj_set_width(level, 80);
        lv_obj_align(level, LV_ALIGN_TOP_RIGHT, 0, 13);

        lv_obj_t *name = uiText(tile, head["groupName"] | "?", &font_courier_18, THEME_TEXT);
        lv_obj_set_style_text_line_space(name, -3, LV_PART_MAIN);
        lv_obj_align(name, LV_ALIGN_BOTTOM_LEFT, 0, 0);

        uiOnTap(tile, onGroup, first);
    }
}
