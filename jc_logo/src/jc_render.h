/* Dibuja la pantalla derecha (logo + bateria + conexion) en un bitmap de
 * 1 bit de 128x32. Se dibuja en coordenadas VERTICALES (32 de ancho x 128
 * de alto, como se ve el teclado) y se gira al formato fisico de la pantalla.
 * Sin dependencias de ZMK/LVGL: se puede probar en una computadora.
 * Requiere definir JC_ORIENTATION (1 o 2) antes de incluirlo. */
#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "jc_logo.h"

#define JC_FB_W 128
#define JC_FB_H 32
#define JC_FB_BYTES ((JC_FB_W / 8) * JC_FB_H) /* 512 */

/* Posiciones verticales (y) de cada bloque */
#define JC_Y_LOGO 10
#define JC_Y_SEP1 60
#define JC_Y_BATT 66
#define JC_Y_TEXT 83
#define JC_Y_SEP2 99
#define JC_Y_LINK 106

static void jc_put(uint8_t *bits, int x, int y) {
    if (x < 0 || x >= 32 || y < 0 || y >= 128) {
        return;
    }
#if JC_ORIENTATION == 1
    int fx = 127 - y, fy = x; /* giro 90 grados a la derecha */
#else
    int fx = y, fy = 31 - x;  /* giro 90 grados a la izquierda */
#endif
    bits[fy * (JC_FB_W / 8) + (fx >> 3)] |= (uint8_t)(0x80 >> (fx & 7));
}

static void jc_fill(uint8_t *bits, int x0, int y0, int x1, int y1) {
    for (int y = y0; y <= y1; y++) {
        for (int x = x0; x <= x1; x++) {
            jc_put(bits, x, y);
        }
    }
}

static void jc_frame(uint8_t *bits, int x0, int y0, int x1, int y1) {
    jc_fill(bits, x0, y0, x1, y0);
    jc_fill(bits, x0, y1, x1, y1);
    jc_fill(bits, x0, y0, x0, y1);
    jc_fill(bits, x1, y0, x1, y1);
}

/* Fuente 3x5 (digitos y %), cada fila = 3 bits (bit2 = columna izquierda) */
static const uint8_t jc_font[11][5] = {
    {7, 5, 5, 5, 7}, /* 0 */
    {2, 6, 2, 2, 7}, /* 1 */
    {7, 1, 7, 4, 7}, /* 2 */
    {7, 1, 7, 1, 7}, /* 3 */
    {5, 5, 7, 1, 1}, /* 4 */
    {7, 4, 7, 1, 7}, /* 5 */
    {7, 4, 7, 5, 7}, /* 6 */
    {7, 1, 1, 1, 1}, /* 7 */
    {7, 5, 7, 5, 7}, /* 8 */
    {7, 5, 7, 1, 7}, /* 9 */
    {5, 1, 2, 4, 5}, /* % */
};

static void jc_glyph(uint8_t *bits, int x, int y, int g) { /* ampliado x2 */
    for (int r = 0; r < 5; r++) {
        for (int c = 0; c < 3; c++) {
            if (jc_font[g][r] & (4 >> c)) {
                jc_fill(bits, x + c * 2, y + r * 2, x + c * 2 + 1, y + r * 2 + 1);
            }
        }
    }
}

static void jc_percent(uint8_t *bits, int y, int level) {
    int g[4], n = 0;
    if (level >= 100) {
        g[n++] = 1; g[n++] = 0; g[n++] = 0;
    } else if (level >= 10) {
        g[n++] = level / 10; g[n++] = level % 10;
    } else {
        g[n++] = level;
    }
    g[n++] = 10; /* % */
    int w = n * 8 - 2;
    int x = (32 - w) / 2;
    for (int i = 0; i < n; i++) {
        jc_glyph(bits, x + i * 8, y, g[i]);
    }
}

static void jc_battery(uint8_t *bits, int y, int level) {
    jc_frame(bits, 2, y, 27, y + 11);        /* cuerpo */
    jc_fill(bits, 28, y + 3, 30, y + 8);     /* polo */
    int fill = (level * 22 + 50) / 100;      /* relleno 0..22 px */
    if (fill > 0) {
        jc_fill(bits, 4, y + 2, 4 + fill - 1, y + 9);
    }
}

static void jc_link(uint8_t *bits, int y, bool connected) {
    if (connected) {
        jc_fill(bits, 3, y, 12, y + 9);      /* dos cuadros unidos */
        jc_fill(bits, 19, y, 28, y + 9);
        jc_fill(bits, 13, y + 4, 18, y + 5);
    } else {
        jc_frame(bits, 3, y, 12, y + 9);     /* cuadros huecos y una X */
        jc_frame(bits, 19, y, 28, y + 9);
        for (int i = 0; i < 5; i++) {
            jc_put(bits, 13 + i, y + 2 + i);
            jc_put(bits, 17 - i, y + 2 + i);
        }
    }
}

/* Dibuja todo en `bits` (JC_FB_BYTES bytes). 1 = pixel encendido. */
static void jc_render(uint8_t *bits, int level, bool connected) {
    if (level < 0) level = 0;
    if (level > 100) level = 100;
    memset(bits, 0, JC_FB_BYTES);

    static const uint8_t logo[] = {JC_LOGO_P_BITS};
    for (int r = 0; r < JC_LOGO_P_H; r++) {
        for (int c = 0; c < 32; c++) {
            if (logo[r * 4 + (c >> 3)] & (0x80 >> (c & 7))) {
                jc_put(bits, c, JC_Y_LOGO + r);
            }
        }
    }
    jc_fill(bits, 4, JC_Y_SEP1, 27, JC_Y_SEP1);
    jc_battery(bits, JC_Y_BATT, level);
    jc_percent(bits, JC_Y_TEXT, level);
    jc_fill(bits, 4, JC_Y_SEP2, 27, JC_Y_SEP2);
    jc_link(bits, JC_Y_LINK, connected);
}
