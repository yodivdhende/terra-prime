#include <lvgl.h>
#include <ui-icons.h>
#include <ui-shell.h>
#include <ui-views.h>

/**
 * Home: four large tiles.
 *
 * Messages and Prints have no data path yet, so neither shows a count: a made-up "2 new" would be
 * read as real by a player. Prints does nothing when tapped.
 */

static void onTile(lv_event_t *event)
{
    switch ((int)(intptr_t)lv_event_get_user_data(event))
    {
    case 0:
        uiGo(uiViewExpertise, 1);
        break;
    case 1:
        uiGo(uiViewImplants);
        break;
    case 2:
        uiGo(uiViewMessages);
        break;
    default:
        break;
    }
}

static void addTile(lv_obj_t *grid, int index, const lv_image_dsc_t *icon, const char *name)
{
    lv_obj_t *tile = uiBox(grid);
    lv_obj_set_size(tile, 148, 92);
    lv_obj_set_style_border_color(tile, THEME_ACCENT, LV_PART_MAIN);
    lv_obj_set_style_border_width(tile, 2, LV_PART_MAIN);
    lv_obj_set_style_pad_hor(tile, 8, LV_PART_MAIN);
    lv_obj_set_style_pad_ver(tile, 6, LV_PART_MAIN);

    lv_obj_align(uiIcon(tile, icon, THEME_ACCENT), LV_ALIGN_TOP_LEFT, 0, 0);

    lv_obj_t *label = lv_label_create(tile);
    lv_label_set_text(label, name);
    lv_obj_set_style_text_font(label, &font_courier_23, LV_PART_MAIN);
    lv_obj_set_style_text_color(label, THEME_TEXT, LV_PART_MAIN);
    lv_obj_align(label, LV_ALIGN_BOTTOM_LEFT, 0, 0);

    uiOnTap(tile, onTile, index);
}

void uiViewHome(int arg)
{
    LV_UNUSED(arg);
    lv_obj_t *screen = uiBegin();
    uiHeaderHome(screen);

    lv_obj_t *grid = uiFill(screen);
    lv_obj_set_flex_flow(grid, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_style_pad_all(grid, 6, LV_PART_MAIN);
    lv_obj_set_style_pad_gap(grid, 6, LV_PART_MAIN);

    addTile(grid, 0, &icon_star, "Expertise");
    addTile(grid, 1, &icon_chip, "Implants");
    addTile(grid, 2, &icon_mail, "Messages");
    addTile(grid, 3, &icon_person, "Prints");
}
