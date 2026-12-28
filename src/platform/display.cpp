#include "display.h"
#include "ui/dashboard.h"

lv_timer_t* setupDisplay(void (*flush)(lv_disp_drv_t*, const lv_area_t*, lv_color_t*),
                         void (*read)(lv_indev_drv_t*, lv_indev_data_t*),
                         void (*configure)(lv_disp_drv_t*), bool live) {
    lv_init();
    static lv_color_t pixels[width * 20];
    static lv_disp_draw_buf_t buffer;
    lv_disp_draw_buf_init(&buffer, pixels, nullptr, width * 20);
    static lv_disp_drv_t display;
    lv_disp_drv_init(&display);
    display.hor_res = width;
    display.ver_res = height;
    display.draw_buf = &buffer;
    display.flush_cb = flush;
    if (configure) configure(&display);
    lv_disp_drv_register(&display);

    static lv_indev_drv_t input;
    lv_indev_drv_init(&input);
    input.type = LV_INDEV_TYPE_POINTER;
    input.read_cb = read;
    lv_indev_drv_register(&input);
    createDashboard(live);
    return input.read_timer;
}
