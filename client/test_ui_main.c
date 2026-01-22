#include <stdio.h>
#include <string.h>
#include "../common/game.h"
#include "../common/cards.h"
#include "client_ui_ncurses.h"

static void fill_dummy_view(game_view_t *v) {
    memset(v, 0, sizeof(*v));

    v->my_id = 0;
    strncpy(v->my_name, "Player_ME", sizeof(v->my_name)-1);
    strncpy(v->other_name, "Player_OPP", sizeof(v->other_name)-1);

    v->other_alive = 1;
    v->other_hand_size = 5;

    v->my_turn = 1;           // e randul meu
    v->deck_remaining = 23;

    // mana mea – punem manual niste carti
    v->my_hand_size = 7;
    v->my_hand[0].type = CARD_ATTACK;
    v->my_hand[1].type = CARD_SKIP;
    v->my_hand[2].type = CARD_FAVOR;
    v->my_hand[3].type = CARD_SHUFFLE;
    v->my_hand[4].type = CARD_SEE_THE_FUTURE;
    v->my_hand[5].type = CARD_DEFUSE;
    v->my_hand[6].type = CARD_TACOCAT;

    // ultima carte jucata
    v->has_discard = 1;
    v->top_discard.type = CARD_ATTACK;

    // See the Future
    v->future_count = 3;
    v->future_cards[0].type = CARD_SKIP;
    v->future_cards[1].type = CARD_ATTACK;
    v->future_cards[2].type = CARD_CATTERMELON;
}

int main(void) {
    game_view_t view;
    fill_dummy_view(&view);

    ui_init();

    char status[128] = "Test UI fara server.";
    int running = 1;

    while (running) {
        ui_draw(&view, status);

        int cmd = ui_get_main_command(&view);
        if (cmd == 'q') {
            running = 0;
        } else if (cmd == 'p') {
            int idx = ui_ask_hand_index(&view);
            if (idx >= 0 && idx < view.my_hand_size) {
                snprintf(status, sizeof(status),
                         "Ai ales sa joci cartea [%d] %s",
                         idx, card_to_string(view.my_hand[idx]));
                // aici NU modificam logica, doar mesajul, e doar test vizual
            } else {
                snprintf(status, sizeof(status),
                         "Index invalid sau anulat.");
            }
        } else if (cmd == 'd') {
            snprintf(status, sizeof(status),
                     "Ai ales sa tragi o carte (doar test, fara logica).");
        }
    }

    ui_shutdown();
    return 0;
}
