#include <lvgl.h>
#include <ui-icons.h>
#include <ui-shell.h>
#include <ui-views.h>

/**
 * Messages: a placeholder showing the design's empty state until there is something to read. The
 * list and the open message come with the messages API (TP-0129).
 */
void uiViewMessages(int arg)
{
    LV_UNUSED(arg);
    lv_obj_t *screen = uiBegin();
    uiHeader(screen, "Messages", uiViewHome);

    lv_obj_t *body = uiFill(screen);
    lv_obj_set_flex_align(body, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_row(body, 12, LV_PART_MAIN);
    uiIcon(body, &icon_mail_large, THEME_LINE);
    lv_obj_t *label = uiText(body, "No messages yet", &font_vt323_22, THEME_DIM);
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
}
