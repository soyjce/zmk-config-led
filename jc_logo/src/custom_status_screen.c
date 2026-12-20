/* Pantalla personalizada: muestra el logo JC fijo en el OLED. */
#include <lvgl.h>
#include "jc_logo.h"

/* --- AJUSTES (si algo se ve mal, cambia solo estos dos) ------------------
 * JC_ORIENTATION: 0 = horizontal, 1 = girado 90 grados a la derecha,
 *                 2 = girado 90 grados a la izquierda.
 *                 Prueba 1 primero; si se ve de lado o de cabeza, prueba 2.
 * JC_INVERT:      1 si el logo sale en negativo (fondo encendido).
 * ------------------------------------------------------------------------ */
#define JC_ORIENTATION 1
#define JC_INVERT 0

#if JC_ORIENTATION == 0
#define JC_BITS JC_BITS_0
#elif JC_ORIENTATION == 1
#define JC_BITS JC_BITS_1
#else
#define JC_BITS JC_BITS_2
#endif

#define JC_W 128
#define JC_H 32

/* Paleta BGRA de 2 colores: indice 0 = apagado, indice 1 = encendido */
#if JC_INVERT
#define JC_PALETTE 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0xFF
#else
#define JC_PALETTE 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
#endif

static const uint8_t jc_map[] __attribute__((aligned(4))) = {JC_PALETTE, JC_BITS};

#if LVGL_VERSION_MAJOR >= 9
static const lv_image_dsc_t jc_img = {
    .header =
        {
            .magic = LV_IMAGE_HEADER_MAGIC,
            .cf = LV_COLOR_FORMAT_I1,
            .flags = 0,
            .w = JC_W,
            .h = JC_H,
            .stride = JC_W / 8,
        },
    .data_size = sizeof(jc_map),
    .data = jc_map,
};
#else
static const lv_img_dsc_t jc_img = {
    .header.cf = LV_IMG_CF_INDEXED_1BIT,
    .header.always_zero = 0,
    .header.reserved = 0,
    .header.w = JC_W,
    .header.h = JC_H,
    .data_size = sizeof(jc_map),
    .data = jc_map,
};
#endif

lv_obj_t *zmk_display_status_screen() {
    lv_obj_t *screen = lv_obj_create(NULL);

#if LVGL_VERSION_MAJOR >= 9
    lv_obj_t *img = lv_image_create(screen);
    lv_image_set_src(img, &jc_img);
#else
    lv_obj_t *img = lv_img_create(screen);
    lv_img_set_src(img, &jc_img);
#endif
    lv_obj_align(img, LV_ALIGN_TOP_LEFT, 0, 0);
    return screen;
}
