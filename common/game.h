#ifndef GAME_H
#define GAME_H

#include <stdint.h>
#include "cards.h"

#define MAX_PLAYERS 2
#define MAX_HAND_CARDS 20
#define MAX_DISCARD 64
#define MAX_NAME_LEN 64
#define MAX_FUTURE_CARDS 3

typedef enum{
    LA_NONE = 0,
    LA_ATTACK,
    LA_SKIP,
    LA_SEE_FUTURE
}last_action_kind_t;

typedef struct{
    int valid;
    int actor; //cine a jucat ultima carte
    last_action_kind_t kind;

    int old_current_player;
    int old_pending_draws[MAX_PLAYERS];

    int old_future_owner;
    int old_future_count;
    card_t old_future_cards[MAX_FUTURE_CARDS];
}last_action_t;

typedef struct
{
    int id_player; //0 sau 1
    char name[MAX_NAME_LEN];
    int alive; // 1 - viu ; 0 = mprt

    card_t hand[MAX_HAND_CARDS];
    int hand_size;
}player_t;

typedef struct
{
    deck_t deck;  // pachet carti de tras
    card_t discard[MAX_DISCARD]; //cartile aruncate
    int discard_size;

    player_t players[MAX_PLAYERS];
    int current_player;

    //pt attack +2 trageri pt adversar; Skip/Draw +1 doar
    int pending_draws[MAX_PLAYERS];

    int future_owner;
    card_t future_cards[MAX_FUTURE_CARDS];
    int future_count;

    // EK defuzat dar inca nepus in deck
    int    pending_ek_owner;            // -1 = niciunul
    int    pending_ek_valid;            // 0 = nu, 1 = exista EK "in aer"
    card_t pending_ek;

    last_action_t last_action;

    int game_over;
}game_t;

//ce vede fiecare jucator - asta trimite serverul la client
typedef struct{
    int my_id;
    char my_name[MAX_NAME_LEN];
    char other_name[MAX_NAME_LEN];

    int my_hand_size;
    card_t my_hand[MAX_HAND_CARDS];

    int other_hand_size;
    int other_alive;

    int my_turn;

    // see the future - doar daca sunt eu owner
    int    future_count;
    card_t future_cards[MAX_FUTURE_CARDS];

    //ultima carte jucata pe care o vad toti playerii
    int has_discard;
    card_t top_discard;

    // cate carti au mai ramas in pachet
    int deck_remaining;
}game_view_t;

//functia pt inceperea unui nou joc (imparte 7 carti + 1 Defuse si pune in pachet N EK(N = nr players - 1))
void game_init(game_t *game, const char *name1, const char *name2);

//pt tragerea unei carti din pachet
//0 nu a explodat
//1 a explodat
//< 0 eroare
int game_draw_card(game_t *game, int player_id, card_t *draw_card);

// dupa ce playerul a dat DEFUSE la un EK, pune EK-ul inapoi in deck la pozitia dorita
// position = 0     => chiar sus
// position = n     => dupa n carti din partea de sus a deck-ului ramas
int game_place_exploding(game_t *game, int player_id, int position);

//pt a juca o carte din mana playerului
int game_play_card(game_t *game, int player_id, int hand_index, int *turn_finished);

int game_is_over(const game_t *game);

int game_get_winner(const game_t *game);

//construim view ul pw care il are un player( ce trimite serverul la client)
void game_build_view(const game_t *game, int player_id, game_view_t *view);

#endif