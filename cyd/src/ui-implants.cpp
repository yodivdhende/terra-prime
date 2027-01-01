#include <Arduino.h>
#include <ArduinoJson.h>
#include <lvgl.h>
#include <api.h>
#include <cache.h>
#include <character.h>
#include <ui-icons.h>
#include <ui-shell.h>
#include <ui-views.h>

/**
 * Implants: the list, one implant opened, and what pressing Activate led to.
 *
 * Rows arrive sorted by slot, so the list reads in the order the implants sit in the body. An
 * implant with `maxCharges` 0 is passive: it shows its description and has nothing to press.
 *
 * The list is read from `api/my/implants` every time it is shown, falling back to the SD copy
 * offline. Activating is `POST api/my/implants/{id}/activate` and has no offline fallback: the
 * server holds the charges. It is never retried, because a request whose answer got lost may
 * already have spent one.
 */

static JsonDocument document;
/** Charges left of the implant just activated, across every fitted copy of it. */
static int chargesAfter = 0;

static JsonObject implantAt(int index)
{
    return document["implants"][index].as<JsonObject>();
}

static void viewDetail(int index);
static void viewActive(int index);
static void viewFailed(int index);

/** A row of charge cells, filled for the charges left. */
static void addCells(lv_obj_t *parent, int left, int max, int width, int height)
{
    lv_obj_t *cells = uiBox(parent);
    lv_obj_set_size(cells, LV_SIZE_CONTENT, height);
    lv_obj_set_flex_flow(cells, LV_FLEX_FLOW_ROW);
    lv_obj_set_style_pad_column(cells, 4, LV_PART_MAIN);
    for (int i = 0; i < max; i++) {
        lv_obj_t *cell = uiBox(cells);
        lv_obj_set_size(cell, width, height);
        lv_obj_set_style_border_width(cell, 2, LV_PART_MAIN);
        lv_obj_set_style_border_color(cell, i < left ? THEME_ACCENT : THEME_LINE, LV_PART_MAIN);
        lv_obj_set_style_bg_color(cell, THEME_ACCENT, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(cell, i < left ? LV_OPA_COVER : LV_OPA_TRANSP, LV_PART_MAIN);
    }
}

/** A row of cells with the count beside it. */
static lv_obj_t *addCharges(lv_obj_t *parent, int left, int max, int width, int height,
                            const char *unit, const lv_font_t *font)
{
    lv_obj_t *line = uiBox(parent);
    lv_obj_set_size(line, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(line, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(line, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(line, 9, LV_PART_MAIN);
    addCells(line, left, max, width, height);

    lv_obj_t *count = lv_label_create(line);
    lv_label_set_text_fmt(count, "%d of %d%s", left, max, unit);
    lv_obj_set_style_text_font(count, font, LV_PART_MAIN);
    lv_obj_set_style_text_color(count, THEME_BODY, LV_PART_MAIN);
    return line;
}

static void onRow(lv_event_t *event)
{
    uiGo(viewDetail, (int)(intptr_t)lv_event_get_user_data(event));
}

static void onList(lv_event_t *event)
{
    LV_UNUSED(event);
    uiGo(uiViewImplants);
}

/** Read the list into `document`. Returns why there is nothing to show, or NULL. */
static const char *load()
{
    document.clear();

    // The version this device believes it is: a stored body for any other character is not used.
    const ApiResult result = apiGet("my/implants", currentCharacter.versionId);
    if (result.body == "") return "No connection, and nothing stored yet.";

    const DeserializationError error = deserializeJson(document, result.body);
    if (error) {
        Serial.print("implants: JSON error ");
        Serial.println(error.c_str());
        return "Could not read your implants.";
    }

    if (document["implants"].as<JsonArray>().size() == 0) return "No implants fitted.";
    return NULL;
}

void uiViewImplants(int arg)
{
    LV_UNUSED(arg);
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Implants", uiViewHome);

    // The request blocks, so put the header and a note on the panel before making it.
    lv_obj_t *wait = uiText(screen, "Loading...", &font_vt323_20, THEME_DIM);
    lv_obj_set_style_pad_all(wait, 9, LV_PART_MAIN);
    lv_refr_now(NULL);
    const char *problem = load();
    lv_obj_delete(wait);

    lv_obj_t *list = uiScroll(screen);
    if (problem != NULL) {
        lv_obj_set_style_pad_all(list, 9, LV_PART_MAIN);
        uiText(list, problem, &font_vt323_20, THEME_BODY);
        return;
    }

    const int count = document["implants"].as<JsonArray>().size();
    for (int i = 0; i < count; i++) {
        JsonObject implant = implantAt(i);
        const int max = implant["maxCharges"] | 0;
        const int left = implant["chargesRemaining"] | 0;

        lv_obj_t *row = uiBox(list);
        lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
        lv_obj_set_style_min_height(row, 67, LV_PART_MAIN);
        lv_obj_set_style_border_color(row, THEME_LINE, LV_PART_MAIN);
        lv_obj_set_style_border_width(row, 1, LV_PART_MAIN);
        lv_obj_set_style_border_side(row, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
        lv_obj_set_style_pad_hor(row, 9, LV_PART_MAIN);
        lv_obj_set_style_pad_ver(row, 5, LV_PART_MAIN);
        lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
        lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
        lv_obj_set_style_pad_column(row, 9, LV_PART_MAIN);
        // The home tile's 42px artwork, drawn at the row's 30px.
        lv_obj_t *icon = uiIcon(row, &icon_chip, left > 0 ? THEME_ACCENT : THEME_DIM);
        lv_obj_set_size(icon, 30, 30);
        lv_image_set_inner_align(icon, LV_IMAGE_ALIGN_STRETCH);

        lv_obj_t *body = uiBox(row);
        lv_obj_set_height(body, LV_SIZE_CONTENT);
        lv_obj_set_flex_grow(body, 1);
        lv_obj_set_flex_flow(body, LV_FLEX_FLOW_COLUMN);
        lv_obj_set_style_pad_row(body, 5, LV_PART_MAIN);
        uiText(body, implant["name"] | "?", &font_courier_18, THEME_TEXT);
        if (max > 0) {
            addCharges(body, left, max, 24, 14, "", &font_vt323_20);
        } else {
            lv_obj_t *teaser = uiText(body, implant["description"] | "", &font_vt323_20, THEME_DIM);
            lv_obj_set_height(teaser, lv_font_get_line_height(&font_vt323_20));
            lv_label_set_long_mode(teaser, LV_LABEL_LONG_DOT);
        }

        uiIcon(row, &icon_chevron, THEME_ACCENT);
        uiOnTap(row, onRow, i);
    }
}

/** POST the activation. False when the server did not answer with a spent charge. */
static bool activate(int index, bool *empty)
{
    const int id = implantAt(index)["id"] | 0;
    const String body = apiPost("my/implants/" + String(id) + "/activate");
    if (body == "") return false;

    JsonDocument answer;
    if (deserializeJson(answer, body)) return false;
    JsonArray implants = answer["implants"].as<JsonArray>();
    if (implants.isNull()) return false;

    *empty = (answer["spent"] | false) == false;
    chargesAfter = 0;
    for (JsonObject entry : implants) {
        if ((entry["id"] | 0) == id) chargesAfter += entry["chargesRemaining"] | 0;
    }

    // Keep the stored list true to the charge just spent, for a prop that goes offline next.
    JsonDocument stored;
    stored["implants"] = implants;
    String serialized = "";
    serializeJson(stored, serialized);
    cacheWrite("my/implants", serialized, currentCharacter.versionId);
    return true;
}

static void onActivate(lv_event_t *event)
{
    const int index = (int)(intptr_t)lv_event_get_user_data(event);
    lv_obj_t *button = (lv_obj_t *)lv_event_get_target(event);

    // Say it is working, and take no second tap: every accepted one spends a charge.
    lv_obj_remove_flag(button, LV_OBJ_FLAG_CLICKABLE);
    lv_label_set_text((lv_obj_t *)lv_obj_get_child(button, 0), "Activating...");
    lv_refr_now(NULL);

    bool empty = false;
    if (!activate(index, &empty)) uiGo(viewFailed, index);
    // Someone else spent the last charge first: the fresh list says which are empty.
    else if (empty) uiGo(uiViewImplants);
    else uiGo(viewActive, index);
}

static void viewDetail(int index)
{
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Implants", uiViewImplants);

    JsonObject implant = implantAt(index);
    const int max = implant["maxCharges"] | 0;
    const int left = implant["chargesRemaining"] | 0;

    lv_obj_t *head = uiBox(screen);
    lv_obj_set_size(head, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_border_color(head, THEME_ACCENT, LV_PART_MAIN);
    lv_obj_set_style_border_width(head, 2, LV_PART_MAIN);
    lv_obj_set_style_border_side(head, LV_BORDER_SIDE_BOTTOM, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(head, 9, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(head, 8, LV_PART_MAIN);
    lv_obj_set_flex_flow(head, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_row(head, 8, LV_PART_MAIN);
    uiText(head, implant["name"] | "?", &font_courier_18, THEME_ACCENT);
    if (max > 0) addCharges(head, left, max, 32, 18, " charges", &font_vt323_22);

    lv_obj_t *text = uiScroll(screen);
    lv_obj_set_style_pad_hor(text, 9, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(text, 8, LV_PART_MAIN);
    uiText(text, implant["description"] | "", &font_vt323_20, THEME_BODY);

    if (max == 0) return;

    lv_obj_t *footer = uiBox(screen);
    lv_obj_set_size(footer, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(footer, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(footer, 6, LV_PART_MAIN);

    if (left > 0) {
        lv_obj_t *button = uiButton(footer, "Activate", onActivate, index);
        lv_obj_set_style_bg_color(button, THEME_ACCENT, LV_PART_MAIN);
        lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN);
        lv_obj_set_style_bg_color(button, THEME_TEXT, LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_bg_opa(button, LV_OPA_COVER, LV_PART_MAIN | LV_STATE_PRESSED);
        lv_obj_set_style_text_color(lv_obj_get_child(button, 0), THEME_BG, LV_PART_MAIN);
        return;
    }

    lv_obj_t *note = uiBox(footer);
    lv_obj_set_size(note, lv_pct(100), 48);
    lv_obj_set_style_border_color(note, THEME_LINE, LV_PART_MAIN);
    lv_obj_set_style_border_width(note, 2, LV_PART_MAIN);
    lv_obj_t *label = lv_label_create(note);
    lv_label_set_text(label, "Empty. Needs a recharge.");
    lv_obj_set_style_text_font(label, &font_vt323_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, THEME_DIM, LV_PART_MAIN);
    lv_obj_center(label);
}

/** The green screen a player can hold up to show the implant was used. */
static void viewActive(int index)
{
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Implants", NULL);
    JsonObject implant = implantAt(index);

    lv_obj_t *body = uiFill(screen);
    lv_obj_set_style_bg_color(body, THEME_ACCENT, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(body, LV_OPA_COVER, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(body, 10, LV_PART_MAIN);
    lv_obj_set_style_pad_top(body, 9, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(body, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_row(body, 6, LV_PART_MAIN);

    lv_obj_t *title = uiBox(body);
    lv_obj_set_size(title, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(title, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(title, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(title, 12, LV_PART_MAIN);
    uiIcon(title, &icon_chip_large, THEME_BG);
    lv_obj_t *active = lv_label_create(title);
    lv_label_set_text(active, "Active");
    lv_obj_set_style_text_font(active, &font_courier_35, LV_PART_MAIN);
    lv_obj_set_style_text_color(active, THEME_BG, LV_PART_MAIN);

    // Name and description scroll together, so a long one never pushes Done off the panel.
    lv_obj_t *text = uiScroll(body);
    lv_obj_set_style_pad_row(text, 4, LV_PART_MAIN);
    lv_obj_set_style_bg_color(text, THEME_BG, LV_PART_SCROLLBAR);
    uiText(text, implant["name"] | "?", &font_courier_18, THEME_BG);
    uiText(text, implant["description"] | "", &font_vt323_20, THEME_BG);

    lv_obj_t *footer = uiBox(body);
    lv_obj_set_size(footer, lv_pct(100), 44);
    lv_obj_t *count = lv_label_create(footer);
    lv_label_set_text_fmt(count, "%d %s left", chargesAfter, chargesAfter == 1 ? "charge" : "charges");
    lv_obj_set_style_text_font(count, &font_vt323_22, LV_PART_MAIN);
    lv_obj_set_style_text_color(count, THEME_BG, LV_PART_MAIN);
    lv_obj_align(count, LV_ALIGN_LEFT_MID, 0, 0);

    lv_obj_t *done = uiButton(footer, "Done", onList, 0);
    lv_obj_set_size(done, 110, 44);
    lv_obj_align(done, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_style_border_width(done, 0, LV_PART_MAIN);
    lv_obj_set_style_bg_color(done, THEME_BG, LV_PART_MAIN);
    lv_obj_set_style_bg_opa(done, LV_OPA_COVER, LV_PART_MAIN);
}

static void viewFailed(int index)
{
    LV_UNUSED(index);
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Implants", NULL);

    lv_obj_t *body = uiFill(screen);
    lv_obj_set_style_pad_hor(body, 9, LV_PART_MAIN);
    lv_obj_set_style_pad_top(body, 14, LV_PART_MAIN);
    lv_obj_set_style_pad_row(body, 12, LV_PART_MAIN);
    uiText(body, "Not activated", &font_courier_23, THEME_ERROR);
    uiText(body, "No connection. Move to a spot with better WiFi and check your charges before you try again.",
           &font_vt323_22, THEME_BODY);

    lv_obj_t *footer = uiBox(screen);
    lv_obj_set_size(footer, lv_pct(100), LV_SIZE_CONTENT);
    lv_obj_set_style_pad_hor(footer, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_bottom(footer, 6, LV_PART_MAIN);
    // Back to the list, which reads the charges again, rather than to the stale detail.
    uiButton(footer, "Back", onList, 0);
}
