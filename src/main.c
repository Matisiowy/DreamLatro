#include <kos.h>
#include <dc/maple.h>
#include <dc/maple/controller.h>

#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#include "game.h"
#include "renderer.h"
#include "vmu.h"

KOS_INIT_FLAGS(INIT_DEFAULT);

int main(int argc, char **argv) {
    (void)argc;
    (void)argv;

    srand(
        (unsigned int)time(NULL)
    );

    renderer_init();

    Game game;

    game_init(&game);

    /*
     * Dreamcast VMU LCD test.
     * Wysyłamy ekran tylko raz przy starcie.
     */
    dreamlatro_vmu_init();
    dreamlatro_vmu_show_menu();

    maple_device_t *controller;
    cont_state_t *state;

    uint32_t old_buttons = 0;

    while(1) {
        controller =
            maple_enum_type(
                0,
                MAPLE_FUNC_CONTROLLER
            );

        if(controller) {
            state =
                (cont_state_t *)
                maple_dev_status(controller);

            if(state) {
                uint32_t buttons =
                    state->buttons;

                if(
                    (buttons & CONT_DPAD_UP) &&
                    !(old_buttons & CONT_DPAD_UP)
                ) {
                    game_move_up(&game);
                }

                if(
                    (buttons & CONT_DPAD_DOWN) &&
                    !(old_buttons & CONT_DPAD_DOWN)
                ) {
                    game_move_down(&game);
                }

                if(
                    (buttons & CONT_DPAD_LEFT) &&
                    !(old_buttons & CONT_DPAD_LEFT)
                ) {
                    game_move_left(&game);
                }

                if(
                    (buttons & CONT_DPAD_RIGHT) &&
                    !(old_buttons & CONT_DPAD_RIGHT)
                ) {
                    game_move_right(&game);
                }

                if(
                    (buttons & CONT_A) &&
                    !(old_buttons & CONT_A)
                ) {
                    game_toggle_card(&game);
                }

                if(
                    (buttons & CONT_B) &&
                    !(old_buttons & CONT_B)
                ) {
                    game_back(&game);
                }

                if(
                    (buttons & CONT_X) &&
                    !(old_buttons & CONT_X)
                ) {
                    game_discard(&game);
                }

                /*
                 * DreamLatro controls:
                 *
                 * A     confirm / select card
                 * B     back
                 * X     discard
                 * Y     play hand
                 * START quick-start from title
                 */

                if(
                    (buttons & CONT_Y) &&
                    !(old_buttons & CONT_Y)
                ) {
                    game_play(&game);
                }

                if(
                    (buttons & CONT_START) &&
                    !(old_buttons & CONT_START)
                ) {
                    if(game.screen == SCREEN_MENU)
                        game_play(&game);
                }

                old_buttons = buttons;
            }
        }

        game_update(&game);
        renderer_draw(&game);
    }

    return 0;
}
