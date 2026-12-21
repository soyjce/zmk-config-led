/* Pantalla derecha: logo JC + bateria + estado de conexion con la izquierda.
 * Todo se dibuja en un solo bitmap (ver jc_render.h) para que se vea parejo
 * y con la orientacion correcta. */
#include <lvgl.h>
#include <zephyr/kernel.h>

#include <zmk/battery.h>
#include <zmk/display.h>
#include <zmk/event_manager.h>
#include <zmk/events/battery_state_changed.h>
#include <zmk/events/split_peripheral_status_changed.h>
#include <zmk/split/bluetooth/peripheral.h>

/* --- AJUSTES (usa los mismos valores que ya te funcionaron) --------------
 * JC_ORIENTATION: 1 = giro a la derecha, 2 = giro a la izquierda.
 * JC_INVERT:      1 si todo sale en negativo (fondo encendido).
 * ------------------------------------------------------------------------ */
#define JC_ORIENTATION 1
#define JC_INVERT 1

#include "jc_render.h"

#if JC_INVERT
#define JC_PALETTE 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0x00, 0x00, 0xFF
#else
#define JC_PALETTE 0x00, 0x00, 0x00, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF
#endif

/* 8 bytes de paleta + 512 de pixeles, en RAM porque se redibuja */
static uint8_t jc_map[8 + JC_FB_BYTES] __attribute__((aligned(4))) = {JC_PALETTE};

static lv_img_dsc_t jc_img = {
    .header.cf = LV_IMG_CF_INDEXED_1BIT,
    .header.always_zero = 0,
    .header.reserved = 0,
    .header.w = JC_FB_W,
    .header.h = JC_FB_H,
    .data_size = sizeof(jc_map),
    .data = jc_map,
};

static lv_obj_t *jc_img_obj;
static int jc_level;
static bool jc_connected;

/* Se llama siempre desde el hilo de la pantalla de ZMK */
static void jc_redraw(void) {
    jc_render(&jc_map[8], jc_level, jc_connected);
    if (jc_img_obj != NULL) {
        lv_obj_invalidate(jc_img_obj);
    }
}

/* ---- bateria ---- */
struct jc_batt_state {
    uint8_t level;
};

static struct jc_batt_state jc_batt_get_state(const zmk_event_t *eh) {
    const struct zmk_battery_state_changed *ev = as_zmk_battery_state_changed(eh);
    return (struct jc_batt_state){
        .level = (ev != NULL) ? ev->state_of_charge : zmk_battery_state_of_charge(),
    };
}

static void jc_batt_update_cb(struct jc_batt_state state) {
    jc_level = state.level;
    jc_redraw();
}

ZMK_DISPLAY_WIDGET_LISTENER(jc_battery, struct jc_batt_state, jc_batt_update_cb,
                            jc_batt_get_state)
ZMK_SUBSCRIPTION(jc_battery, zmk_battery_state_changed);

/* ---- conexion con la mitad izquierda ---- */
struct jc_conn_state {
    bool connected;
};

static struct jc_conn_state jc_conn_get_state(const zmk_event_t *eh) {
    (void)eh;
    return (struct jc_conn_state){.connected = zmk_split_bt_peripheral_is_connected()};
}

static void jc_conn_update_cb(struct jc_conn_state state) {
    jc_connected = state.connected;
    jc_redraw();
}

ZMK_DISPLAY_WIDGET_LISTENER(jc_conn, struct jc_conn_state, jc_conn_update_cb, jc_conn_get_state)
ZMK_SUBSCRIPTION(jc_conn, zmk_split_peripheral_status_changed);

lv_obj_t *zmk_display_status_screen() {
    lv_obj_t *screen = lv_obj_create(NULL);

    jc_img_obj = lv_img_create(screen);
    lv_img_set_src(jc_img_obj, &jc_img);
    lv_obj_align(jc_img_obj, LV_ALIGN_TOP_LEFT, 0, 0);

    jc_redraw();
    jc_battery_init();
    jc_conn_init();
    return screen;
}
