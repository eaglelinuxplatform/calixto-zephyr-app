#include "lvgl.h"

LV_IMG_DECLARE(calixto);

void calixto_screen_create(void)
{
    lv_obj_t *screen = lv_obj_create(NULL);

    lv_obj_set_style_bg_color(screen, lv_color_white(), LV_PART_MAIN);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, LV_PART_MAIN);

    lv_obj_set_style_pad_all(screen, 0, LV_PART_MAIN);
    lv_obj_set_style_border_width(screen, 0, LV_PART_MAIN);

    lv_obj_t *img = lv_img_create(screen);

    lv_img_set_src(img, &calixto);

    lv_obj_center(img);

    lv_scr_load(screen);
}