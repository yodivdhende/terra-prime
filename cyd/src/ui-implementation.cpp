// Arduino-TFT_eSPI board-template main routine. There's a TFT_eSPI create+flush driver already in LVGL-9.1 but we create our own here for more control (like e.g. 16-bit color swap).

#include <lvgl.h>
#include <TFT_eSPI.h>
#include <ui/ui.h>
#include <globals.h>
#include <ui-shell.h>
#include <ui-views.h>
#include <XPT2046_Touchscreen.h>

/*Don't forget to set Sketchbook location in File/Preferences to the path of your UI project (the parent foder of this INO file)*/
// Deliberately file-local copies of what `globals.cpp` exports: the display buffer below is sized
// at compile time, which an `extern const` cannot do.
static const uint16_t displayWidth  = 320;
static const uint16_t displayHeight = 240;

/*Loading sreen*/




/*Change to your screen resolution*/
enum
{
    SCREENBUFFER_SIZE_PIXELS = displayWidth * displayHeight / 10
};
static lv_color_t buf[SCREENBUFFER_SIZE_PIXELS];

uint16_t touchScreenMinimumX = 200, touchScreenMaximumX = 3700, touchScreenMinimumY = 240,touchScreenMaximumY = 3800; //Chạy Calibration để lấy giá trị mỗi màn hình mỗi khácj

#if LV_USE_LOG != 0
/* Serial debugging */
void my_print(const char *buf)
{
    Serial.printf(buf);
    Serial.flush();
}
#endif

/* Display flushing */
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *pixelmap)
{
    uint32_t w = (area->x2 - area->x1 + 1);
    uint32_t h = (area->y2 - area->y1 + 1);

    if (LV_COLOR_16_SWAP)
    {
        size_t len = lv_area_get_size(area);
        lv_draw_sw_rgb565_swap(pixelmap, len);
    }

    tft.startWrite();
    tft.setAddrWindow(area->x1, area->y1, w, h);
    tft.pushColors((uint16_t *)pixelmap, w * h, true);
    tft.endWrite();

    lv_disp_flush_ready(disp);
}

#if BOARD_SHARED_SPI
/** One bus and one set of pins: chip select alone decides who is being read. */
static bool readTouch(TS_Point &point)
{
    const bool touched = ts.touched();
    if (touched) point = ts.getPoint();
    return touched;
}
#else
/**
 * The touch controller and the SD card sit on different pins of the same SPI peripheral. Its clock
 * and data-out reach both sets of pins, but it listens to one data-in pin at a time, and mounting
 * the card claims that for the card. So it is borrowed for each touch reading and handed back.
 * Nothing can use the card in between: everything here runs from `loop()`, one thing at a time.
 */
static void listenToSpiPin(uint8_t pin)
{
    pinMatrixInAttach(pin, VSPIQ_IN_IDX, false);
}

static bool readTouch(TS_Point &point)
{
    listenToSpiPin(XPT2046_MISO);
    const bool touched = ts.touched();
    if (touched) point = ts.getPoint();
    listenToSpiPin(MISO);
    return touched;
}
#endif

/*Read the touchpad*/
void my_touchpad_read(lv_indev_t *indev_driver, lv_indev_data_t *data)
{
    TS_Point p;
    if (readTouch(p))
    {
        // Some very basic auto calibration so it doesn't go out of range
        if (p.x < touchScreenMinimumX)
            touchScreenMinimumX = p.x;
        if (p.x > touchScreenMaximumX)
            touchScreenMaximumX = p.x;
        if (p.y < touchScreenMinimumY)
            touchScreenMinimumY = p.y;
        if (p.y > touchScreenMaximumY)
            touchScreenMaximumY = p.y;
        // Map this to the pixel position
        data->point.x = map(p.x, touchScreenMinimumX, touchScreenMaximumX, 1, displayWidth);  /* Touchscreen X calibration */
        data->point.y = map(p.y, touchScreenMinimumY, touchScreenMaximumY, 1, displayHeight); /* Touchscreen Y calibration */
        data->state = LV_INDEV_STATE_PR;

        // Serial.print( "Touch x " );
        // Serial.print( data->point.x );
        // Serial.print( " y " );
        // Serial.println( data->point.y );
    }
    else
    {
        data->state = LV_INDEV_STATE_REL;
    }
}

/*Set tick routine needed for LVGL internal timings*/
static uint32_t my_tick_get_cb(void) { return millis(); }

void uiSetup()
{
    String LVGL_Arduino = "Hello Arduino! ";
    LVGL_Arduino += String('V') + lv_version_major() + "." + lv_version_minor() + "." + lv_version_patch();

    Serial.println(LVGL_Arduino);
    Serial.println("I am LVGL_Arduino");

    lv_init();
#if LV_USE_LOG != 0
    lv_log_register_print_cb(my_print); /* register print function for debugging */
#endif

    tft.setRotation(1); /* Landscape orientation, flipped */

    static lv_disp_t *disp;
    disp = lv_display_create(displayWidth, displayHeight);
    lv_display_set_buffers(disp, buf, NULL, SCREENBUFFER_SIZE_PIXELS * sizeof(lv_color_t), LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(disp, my_disp_flush);

    static lv_indev_t *indev;
    indev = lv_indev_create();
    lv_indev_set_type(indev, LV_INDEV_TYPE_POINTER);
    lv_indev_set_read_cb(indev, my_touchpad_read);

    lv_tick_set_cb(my_tick_get_cb);

    // The theme `ui_init()` would set, for the generated loading, loot and virus screens. It is not
    // called itself: it would also build the generated home, list and header this UI replaces.
    lv_display_set_theme(disp, lv_theme_default_init(disp, lv_palette_main(LV_PALETTE_BLUE),
                                                     lv_palette_main(LV_PALETTE_RED), true,
                                                     LV_FONT_DEFAULT));
    uiShellStart(uiViewHome);

    Serial.println("Setup done");
}

void uiLoop()
{
    lv_timer_handler(); /* let the GUI do its work */
    delay(5);
}
