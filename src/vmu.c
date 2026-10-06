#include "vmu.h"

#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/vmu.h>
#include <dc/vmu_fb.h>

#include <stdio.h>

static vmufb_t g_vmu_fb;
static maple_device_t *g_vmu_lcd = NULL;
static const vmufb_font_t *g_vmu_font = NULL;

void dreamlatro_vmu_init(void) {
    g_vmu_lcd =
        maple_enum_type(
            0,
            MAPLE_FUNC_LCD
        );

    g_vmu_font =
        vmu_get_font();

    if(g_vmu_lcd) {
        printf(
            "DreamLatro: VMU LCD found\n"
        );
    }
    else {
        printf(
            "DreamLatro: no VMU LCD found\n"
        );
    }
}

void dreamlatro_vmu_show_menu(void) {
    if(!g_vmu_lcd || !g_vmu_font)
        return;

    vmufb_clear(
        &g_vmu_fb
    );

    /*
     * VMU LCD = 48x32.
     *
     * Dwie linie:
     *
     *      DREAM
     *      LATRO
     */

    vmufb_print_string_into(
        &g_vmu_fb,
        g_vmu_font,
        9,
        6,
        30,
        6,
        0,
        "DREAM"
    );

    vmufb_print_string_into(
        &g_vmu_fb,
        g_vmu_font,
        9,
        18,
        30,
        6,
        0,
        "LATRO"
    );

    vmufb_present(
        &g_vmu_fb,
        g_vmu_lcd
    );

    printf(
        "DreamLatro: VMU menu screen sent\n"
    );
}

void dreamlatro_vmu_clear(void) {
    if(!g_vmu_lcd)
        return;

    vmufb_clear(
        &g_vmu_fb
    );

    vmufb_present(
        &g_vmu_fb,
        g_vmu_lcd
    );
}
