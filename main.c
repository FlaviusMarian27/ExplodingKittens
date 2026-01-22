#include <stdio.h>
#include <stdlib.h>
#include <time.h>

#include "common/cards.h"
#include "common/game.h"

// ---------- helperi de print ----------

static void print_player(const game_t *g, int pid) {
    const player_t *p = &g->players[pid];

    printf("=== Player %d (%s) ===\n", pid, p->name);
    printf("  alive = %d, hand_size = %d\n", p->alive, p->hand_size);

    for (int i = 0; i < p->hand_size; ++i) {
        printf("    [%d] %s\n", i, card_to_string(p->hand[i]));
    }
    printf("\n");
}

static void print_deck(const game_t *g) {
    const deck_t *d = &g->deck;
    int remaining = d->size - d->index;

    printf("=== Deck ===\n");
    printf("  size = %d, index = %d, remaining = %d\n",
           d->size, d->index, remaining);

    for (int i = d->index; i < d->size; ++i) {
        printf("    [%d] %s\n", i, card_to_string(d->cards[i]));
    }
    printf("\n");
}

static void print_view(const game_view_t *v) {
    printf("=== VIEW for player %d ===\n", v->my_id);
    printf("  My name:     %s\n", v->my_name);
    printf("  Other name:  %s\n", v->other_name);
    printf("  My turn:     %d\n", v->my_turn);
    printf("  My hand (%d):\n", v->my_hand_size);
    for (int i = 0; i < v->my_hand_size; ++i) {
        printf("    [%d] %s\n", i, card_to_string(v->my_hand[i]));
    }
    printf("  Other hand size: %d, other alive: %d\n",
           v->other_hand_size, v->other_alive);

    if (v->has_discard) {
        printf("  Top discard: %s\n", card_to_string(v->top_discard));
    } else {
        printf("  Top discard: (none)\n");
    }

    printf("  Deck remaining: %d\n", v->deck_remaining);

    if (v->future_count > 0) {
        printf("  SeeTheFuture (%d):\n", v->future_count);
        for (int i = 0; i < v->future_count; ++i) {
            printf("    future[%d] = %s\n",
                   i, card_to_string(v->future_cards[i]));
        }
    }
    printf("\n");
}

// cauta o carte de un anumit tip in mana unui player
static int find_card_in_hand(const player_t *p, card_type_t type) {
    for (int i = 0; i < p->hand_size; ++i) {
        if (p->hand[i].type == type) {
            return i;
        }
    }
    return -1;
}

int main(void) {
    srand((unsigned)time(NULL));

    game_t game;
    game_init(&game, "Alice", "Bob");

    printf("\n=== AFTER game_init ===\n");
    print_player(&game, 0);
    print_player(&game, 1);
    print_deck(&game);

    // testam game_build_view pentru player 0
    game_view_t view0;
    game_build_view(&game, 0, &view0);
    print_view(&view0);

    // testam game_play_card cu SEE_THE_FUTURE sau SHUFFLE (daca exista)
    int turn_finished = 0;
    int idx = find_card_in_hand(&game.players[0], CARD_SEE_THE_FUTURE);
    if (idx < 0) {
        idx = find_card_in_hand(&game.players[0], CARD_SHUFFLE);
    }

    if (idx >= 0) {
        printf(">>> Player 0 joaca o carte din mana (index %d): %s\n",
               idx, card_to_string(game.players[0].hand[idx]));
        game_play_card(&game, 0, idx, &turn_finished);
        printf("  turn_finished = %d\n\n", turn_finished);

        game_build_view(&game, 0, &view0);
        print_view(&view0);
    } else {
        printf(">>> Player 0 nu are SEE_THE_FUTURE sau SHUFFLE de testat.\n\n");
    }

    // acum simulam un joc simplu in care jucatorii doar trag carti
    // (fara sa joace alte carti din mana)
    printf("=== SIMULARE AUTO: jucatorii doar trag carti pana explodeaza cineva ===\n");

    while (!game_is_over(&game)) {
        int pid = game.current_player;
        player_t *p = &game.players[pid];

        if (!p->alive) {
            // ar trebui sa nu se intample, dar verificam
            printf("Player %d este mort, sarim peste.\n", pid);
            // cautam pe celalalt
            game.current_player = 1 - pid;
            continue;
        }

        printf("\n--- Tura jucatorului %d (%s) ---\n",
               pid, p->name);

        game_view_t v;
        game_build_view(&game, pid, &v);
        print_view(&v);

        card_t drawn;
        int rc = game_draw_card(&game, pid, &drawn);

        if (rc < 0) {
            printf("Eroare la game_draw_card (rc=%d)\n", rc);
            break;
        }

        printf("Player %d a tras: %s (rc=%d)\n",
               pid, card_to_string(drawn), rc);

        if (rc == 2) {
            // a tras EK, a dat Defuse, trebuie sa puna EK inapoi in deck
            int used      = game.deck.index;
            int remaining = game.deck.size - used;

            printf("  (DEFUSE) Player %d trebuie sa puna EK inapoi in deck.\n", pid);
            printf("  Deck remaining = %d -> pozitii posibile [0..%d]\n",
                   remaining, remaining);

            // ca test, punem EK mereu "0" (chiar sus)
            int pos = 0;
            printf("  Il punem pe pozitia %d (chiar sus).\n", pos);

            int rc_place = game_place_exploding(&game, pid, pos);
            printf("  game_place_exploding rc = %d\n", rc_place);
        } else if (rc == 1) {
            // a murit
            printf("  Player %d EXPLODEAZA si moare.\n", pid);
        }

        // afisam rapid starea
        printf("Stare dupa tura:\n");
        print_player(&game, 0);
        print_player(&game, 1);
        printf("Deck: size=%d, index=%d, remaining=%d\n",
               game.deck.size, game.deck.index, game.deck.size - game.deck.index);
    }

    int winner = game_get_winner(&game);
    if (winner >= 0) {
        printf("\n=== JOC TERMINAT ===\n");
        printf("Castigator: player %d (%s)\n",
               winner, game.players[winner].name);
    } else {
        printf("\nJocul s-a terminat dar nu am un castigator clar (winner=%d)\n",
               winner);
    }

    return 0;
}
