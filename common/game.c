#include "game.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// functii auxiliare

//adaugam o carte in mana jucatorului
static int player_add_card(player_t *player, card_t card){
    if (player == NULL){
        fprintf(stderr, "player_add_card: player is NULL\n");
        return -1;
    }

    if (player->hand_size >= MAX_HAND_CARDS){
        fprintf(stderr, "player_add_card: full hand (hand_size=%d)\n", player->hand_size);
        return -1;
    }

    player->hand[player->hand_size++] = card;
    return 0;
}

//scoaterea unei carti de pe indexul x din mana player ului
static int player_remove_card(player_t *player, int index, card_t *card_out){
    if (player == NULL){
        fprintf(stderr, "player_remove_card: player is NULL\n");
        return -1;
    }

    if (index < 0 || index >= player->hand_size){
        fprintf(stderr, "player_remove_card: invalid index %d (hand_size=%d)\n",index, player->hand_size);
        return -1;
    }

    if (card_out){
        *card_out = player->hand[index];
    }

    for (int i = index; i < player->hand_size - 1; i++){
        player->hand[i] = player->hand[i + 1];
    }

    player->hand_size--;
    return 0;
}

// pune o carte in gramada carti jucate
static int game_discard_card(game_t *game, card_t card){
    if (game == NULL){
        fprintf(stderr, "game_discard_card: game is NULL\n");
        return -1;
    }

    if (game->discard_size >= MAX_DISCARD){
        fprintf(stderr, "game_discard_card: full discard (size=%d)\n", game->discard_size);
        return -1;
    }

    game->discard[game->discard_size++] = card;
    return 0;
}

static int count_alive(const game_t *game){
    if (game == NULL){
        fprintf(stderr, "count_alive: game is NULL\n");
        return 0;
    }

    int alive = 0;
    for (int i = 0; i < MAX_PLAYERS; i++){
        if (game->players[i].alive == 1){
            alive = alive + 1;
        }
    }

    return alive;
}

//folosit pt defuse cand trebuie pus la loc un EK(inseram pe pozitie dorita)
static void deck_insert_at(deck_t *deck, int position, card_t card){
    if (deck == NULL){
        fprintf(stderr, "deck_insert_at: deck is NULL\n");
        return;
    }

    if (deck->size >= MAX_DECK_CARDS){
        fprintf(stderr, "deck_insert_at: full deck (size=%d)\n", deck->size);
        return;
    }

    if (position < 0){
        position = 0;
    }

    if (position >= deck->size){
        position = deck->size;
    }

    for (int i = deck->size; i > position; i--){
        deck->cards[i] = deck->cards[i - 1];
    }

    deck->cards[position] = card;
    deck->size++;
}

static void last_action_clear(game_t *g) {
    memset(&g->last_action, 0, sizeof(g->last_action));
    g->last_action.kind = LA_NONE;
}

static void last_action_save(game_t *g, int actor, last_action_kind_t kind) {
    g->last_action.valid = 1;
    g->last_action.actor = actor;
    g->last_action.kind  = kind;

    g->last_action.old_current_player = g->current_player;
    g->last_action.old_pending_draws[0] = g->pending_draws[0];
    g->last_action.old_pending_draws[1] = g->pending_draws[1];

    g->last_action.old_future_owner = g->future_owner;
    g->last_action.old_future_count = g->future_count;
    for (int i = 0; i < MAX_FUTURE_CARDS; i++) {
        g->last_action.old_future_cards[i] = g->future_cards[i];
    }
}

// returneaza 1 daca a anulat ceva, 0 daca nu avea ce anula
static int apply_nope(game_t *g, int player_id) {
    if (!g->last_action.valid){
        return 0;
    }

    // simplificat: anulezi doar actiunea adversarului
    if (g->last_action.actor == player_id) return 0;

    // restore snapshot
    g->current_player   = g->last_action.old_current_player;
    g->pending_draws[0] = g->last_action.old_pending_draws[0];
    g->pending_draws[1] = g->last_action.old_pending_draws[1];

    g->future_owner = g->last_action.old_future_owner;
    g->future_count = g->last_action.old_future_count;
    for (int i = 0; i < MAX_FUTURE_CARDS; i++) {
        g->future_cards[i] = g->last_action.old_future_cards[i];
    }

    last_action_clear(g);
    return 1;
}

//==============API ul==============================

//funct pt inceperea si impartirea cartilor 7 + Defuse + N EK(N = total players - 1)
void game_init(game_t *game, const char *name1, const char *name2){
    if (game == NULL){
        fprintf(stderr, "game_init: game is NULL\n");
        return;
    }

    memset(game, 0, sizeof(*game));
    last_action_clear(game);
    game->pending_ek_owner = -1;
    game->pending_ek_valid = 0;

    //1) Initializarea pachetului cu cele 40 de carti
    deck_t full_deck;
    deck_init(&full_deck);
    deck_shuffle(&full_deck);

    //2) separea cartii EK si defuse
    card_t exploding_card[16];
    int exploding_card_count = 0;

    card_t defuse_card[16];
    int defuse_card_count = 0;

    card_t other_cards[MAX_DECK_CARDS];
    int other_card_count = 0;

    card_t card;
    while (deck_draw(&full_deck,&card)){
        if (card.type == CARD_EXPLODING_KITTEN){
            if (exploding_card_count < 16){
                exploding_card[exploding_card_count++] = card;
            }else{
                fprintf(stderr, "game_init: too many EK cards, will be ignore\n");
            }
        }else if (card.type == CARD_DEFUSE){
            if (defuse_card_count < 16){
                defuse_card[defuse_card_count++] = card;
            }else{
                fprintf(stderr, "game_init: too many DEFUSE cards, will be ignore\n");
            }
        }else{
            if (other_card_count < MAX_DECK_CARDS){
                other_cards[other_card_count++] = card;
            }else{
                fprintf(stderr, "game_init: too many other cards, will be ignore\n");
            }
        }
    }

    //3) setam fiecare 2 jucatori
    const char *names[MAX_PLAYERS] = {name1,name2};
    for (int p = 0; p < MAX_PLAYERS; p++){
        game->players[p].id_player = p;
        game->players[p].alive = 1;
        game->players[p].hand_size = 0;

        if (names[p]){
            strncpy(game->players[p].name, names[p], sizeof(game->players[p].name) - 1);
            game->players[p].name[sizeof(game->players[p].name) - 1] = '\0';
        }else{
            snprintf(game->players[p].name, sizeof(game->players[p].name), "Player %d",p);
        }
    }

    //4) fiecare jucator va primi 7 carti + DEFUSE
    for (int p = 0; p < MAX_PLAYERS; p++){
        for (int c = 0; c < 7; c++){
            if (other_card_count <= 0){
                fprintf(stderr, "game_init: not enough 'other' cards for player %d\n",p);
                break;
            }

            int idx = rand() % other_card_count;

            card_t picked_card = other_cards[idx];
            other_cards[idx] = other_cards[other_card_count - 1];
            other_card_count--;

            if (player_add_card(&game->players[p], picked_card) != 0){
                fprintf(stderr, "game_init: player_add_card failed for player %d at c=%d\n", p, c);
            }
        }
    }

    //5) impartim defuse pt fiecare(cate 1)
    for (int p = 0; p < MAX_PLAYERS; p++){
        if (defuse_card_count <= 0){
            fprintf(stderr,"game_init: not enough 'defuse' cards for player %d\n",p);
        }else{
            defuse_card_count--;
            card_t defuse = defuse_card[defuse_card_count];
            if (player_add_card(&game->players[p], defuse) != 0){
                fprintf(stderr, "game_init: player_add_card DEFUSE failed for player %d\n", p);
            }
        }
    }

    //6) construirea pachetului
    deck_t final_deck;
    final_deck.size = 0;
    final_deck.index = 0;

    int num_players = MAX_PLAYERS;
    int ek_to_add = num_players - 1;

    for (int i = 0; i < ek_to_add && exploding_card_count > 0; i++){
        exploding_card_count--;
        final_deck.cards[final_deck.size++] = exploding_card[exploding_card_count];
    }

    while (defuse_card_count > 0){
        defuse_card_count--;
        final_deck.cards[final_deck.size++] = defuse_card[defuse_card_count];
    }

    while (other_card_count > 0){
        other_card_count--;
        final_deck.cards[final_deck.size++] = other_cards[other_card_count];
    }

    /*
        40 carti in total
        player 1 = 7 + Defuse
        player 2 = 7 + Defuse
        => 16 carti

        => 40 - 14 other cards - 5 EK - 2 DEFUSE = 21 carti
        4 DEFUSE
        1 EK
        16 other cards
     */

    deck_shuffle(&final_deck);

    game->deck = final_deck;
    game->discard_size = 0;

    game->current_player = 0; //incepe primu player adica 0
    game->pending_draws[0] = 1; // trage o carte la final de tura normal
    game->pending_draws[1] = 0;

    game->future_owner = -1;
    game->future_count = 0;
    game->game_over = 0;

    fprintf(stderr, "game_init: done. P0 hand=%d, P1 hand=%d, deck.size=%d\n",
            game->players[0].hand_size,game->players[1].hand_size,game->deck.size);
}

// pt tragerea unei carti din pachet
//  0 = ok, carte normala
//  1 = a explodat (nu a avut Defuse -> moare)
//  2 = a tras EK, a folosit Defuse, trebuie sa aleaga unde pune EK in deck
// <0 = eroare
int game_draw_card(game_t *game, int player_id, card_t *draw_card){
    if (game == NULL){
        fprintf(stderr, "game_draw_card: game is NULL\n");
        return -1;
    }

    if (player_id < 0 || player_id >= MAX_PLAYERS){
        fprintf(stderr, "game_draw_card: player_id out of range\n");
        return -1;
    }

    // daca exista deja un EK "in aer", trebuie intai plasat
    if (game->pending_ek_valid == 1 && game->pending_ek_owner == player_id){
        fprintf(stderr,"game_draw_card: player %d must place pending EK before drawing again\n", player_id);
        return -5;
    }

    player_t *player = &game->players[player_id];
    if (player->alive == 0){
        fprintf(stderr, "game_draw_card: player %d is already dead\n", player_id);
        return -2;
    }

    card_t card;
    if (deck_draw(&game->deck, &card) == 0){
        fprintf(stderr, "game_draw_card: deck is empty\n");
        return -3;
    }

    if (card.type == CARD_EXPLODING_KITTEN){
        int defuse_index = -1;

        //cautare DEFUSE in hand
        for (int i = 0; i < player->hand_size; i++){
            if (player->hand[i].type == CARD_DEFUSE){
                defuse_index = i;
                break;
            }
        }

        if (defuse_index >= 0){
            //are DEFUSE -> se salveaza
            card_t defuse_card;
            player_remove_card(player, defuse_index, &defuse_card);
            game_discard_card(game,defuse_card);

            //pastram EK dupa DEFUSE
            game->pending_ek_owner = player_id;
            game->pending_ek_valid = 1;
            game->pending_ek = card;

            if (draw_card){
                *draw_card = card;
            }

            // nu connsumam inca pending_draws si nu schimbsm current_player
            return 2;
        }else{
            // NU are DEFUSE -> moare
            player->alive = 0;
            game_discard_card(game,card);

            if (draw_card){
                *draw_card = card;
            }

            if (count_alive(game) <= 1){
                game->game_over = 1;
            }

            return 1;
        }
    }else{
        // carte normala -> intra in mana
        if (player_add_card(player, card) != 0){
            fprintf(stderr, "game_draw_card: player_add_card failed for player %d\n", player_id);
            return -4;
        }

        if (draw_card){
            *draw_card = card;
        }

        // a consumat o tragere obligatorie
        if (game->pending_draws[player_id] > 0){
            game->pending_draws[player_id]--;
        }

        if (game->pending_draws[player_id] <= 0){
            int other = 1 - player_id;
            if (game->pending_draws[other] <= 0){
                game->pending_draws[other] = 1;
            }
            game->current_player = other;
            // curata "see the future" cand se termina tura
            game->future_owner = -1;
            game->future_count = 0;

            // si aici e okay sa "expire" si ultima actiune anulabila
            last_action_clear(game);
        }

        return 0;
    }
}

// dupa ce playerul a dat DEFUSE la un EK, pune EK-ul inapoi in deck la pozitia dorita
int game_place_exploding(game_t *game, int player_id, int position){
    if (game == NULL){
        fprintf(stderr, "game_place_exploding: game is NULL\n");
        return -1;
    }

    if (player_id < 0 || player_id >= MAX_PLAYERS){
        fprintf(stderr, "game_place_exploding: player_id out of range\n");
        return -1;
    }

    if (!game->pending_ek_valid || game->pending_ek_owner != player_id){
        fprintf(stderr,"game_place_exploding: no pending EK for player %d (valid=%d owner=%d)\n",
                player_id,game->pending_ek_valid,game->pending_ek_owner);
        return -2;
    }

    // pozitia este relativa la varful deck-ului ramas:
    // 0 = chiar sus, remaining = sub ultima carte
    int used      = game->deck.index;
    int remaining = game->deck.size - used;

    if (position < 0){
        position = 0;
    }

    if (position > remaining){
        position = remaining;
    }

    int absolute_position = used + position;
    deck_insert_at(&game->deck,absolute_position,game->pending_ek);

    // restabilim la valorile deafult pending EK
    game->pending_ek_valid = 0;
    game->pending_ek_owner = -1;

    if (game->pending_draws[player_id] > 0){
        game->pending_draws[player_id]--;
    }

    if (game->pending_draws[player_id] <= 0){
        int other = 1 - player_id;
        if (game->pending_draws[other] <= 0){
            game->pending_draws[other] = 1;
        }
        game->current_player = other;
    }

    return 0;
}

//pt a juca o carte din mana playerului
int game_play_card(game_t *game, int player_id, int hand_index, int *turn_finished){
    if (game == NULL){
        fprintf(stderr, "game_play_card: game is NULL\n");
        return -1;
    }

    if (player_id < 0 || player_id >= MAX_PLAYERS){
        fprintf(stderr, "game_play_card: player_id out of range\n");
        return -1;
    }

    // nu lasam pe altcineva sa joace carte cand nu e randul lui
    if (game->current_player != player_id){
        fprintf(stderr, "game_play_card: not this player's turn (%d)\n", player_id);
        return -6;
    }

    // daca are EK "in aer", trebuie sa-l plaseze inainte sa mai joace carti
    if (game->pending_ek_valid && game->pending_ek_owner == player_id){
        fprintf(stderr,"game_play_card: player %d must place pending EK before playing cards\n",player_id);
        return -5;
    }

    if (turn_finished){
        *turn_finished = 0;
    }

    player_t *player = &game->players[player_id];
    if (player->alive == 0){
        fprintf(stderr, "game_play_card: player %d is dead\n", player_id);
        return -2;
    }

    card_t card;
    if (player_remove_card(player, hand_index, &card) != 0){
        fprintf(stderr, "game_play_card: invalid hand_index %d\n", hand_index);
        return -3;
    }

    // orice carte jucata merge in discard
    game_discard_card(game, card);
    int other = 1 - player_id;

    switch (card.type){
        case CARD_SHUFFLE:
            last_action_clear(game);
            //reamesta cartile
            deck_shuffle(&game->deck);
            break;

        case CARD_ATTACK:
            last_action_save(game, player_id, LA_ATTACK);
            // iti termini tura fara sa tragi
            // adversarul trebuie sa traga de 2 ori (2 "ture" fortate)
            // daca are cumva SKIP atunci trage doar o tura fortata(urmeaza implementarea pentru acest caz)
            game->pending_draws[player_id] = 0;
            game->pending_draws[other] += 2;

            if (turn_finished){
                *turn_finished = 1;
            }
            game->current_player = other;
            break;

        case CARD_SKIP:
            last_action_save(game, player_id, LA_SKIP);

            // sari tragerea curenta (consumi o tragere obligatorie)
            if (game->pending_draws[player_id] > 0){
                game->pending_draws[player_id]--;
            }

            if (game->pending_draws[player_id] <= 0){
                if (game->pending_draws[other] <= 0){
                    game->pending_draws[other] = 1;
                }
                game->current_player = other;
            }

            if (turn_finished){
                *turn_finished = 1;
            }
            break;

        case CARD_FAVOR:
            last_action_clear(game);
            // adversarul iti da o carte random din mana
            if (game->players[other].hand_size > 0){
                int idx = rand() % game->players[other].hand_size;
                card_t stolen;
                if (player_remove_card(&game->players[other], idx, &stolen) == 0){
                    player_add_card(player, stolen);
                }
            }
            // tura continua
            break;

        case CARD_SEE_THE_FUTURE:{
                last_action_save(game, player_id, LA_SEE_FUTURE);
                // vezi primele 3 carti din deck (sau mai putine daca nu exista)
                game->future_owner = player_id;
                game->future_count = 0;

                int max = MAX_FUTURE_CARDS;
                int avail = game->deck.size - game->deck.index;
                if (avail < max){
                    max = avail;
                }

                for (int i = 0; i < max; i++){
                    game->future_cards[i] = game->deck.cards[game->deck.index + i];
                    game->future_count++;
                }
                break;
        }

        case CARD_NOPE:{
                int canceled = apply_nope(game, player_id);
                (void)canceled;
                break;
        }

        default:
            // pisicile si alte carti simple nu fac nimic special aici
            last_action_clear(game);
            break;
    }

    return 0;
}

int game_is_over(const game_t *game){
    if (game == NULL){
        fprintf(stderr, "game_init: game is NULL\n");
        return 1;
    }

    if (game->game_over == 1){
        return 1;
    }

    return (count_alive(game) <= 1);
}

int game_get_winner(const game_t *game){
    if (game == NULL){
        return -1;
    }

    if (game_is_over(game) != 1){
        return -1;
    }

    for (int p = 0; p < MAX_PLAYERS; p++){
        if (game->players[p].alive == 1)
        {
            return game->players[p].id_player;
        }
    }

    return -1;
}

//construim view ul pw care il are un player(ce trimite serverul la client)
void game_build_view(const game_t *game, int player_id, game_view_t *view){
    if (game == NULL || view == NULL){
        fprintf(stderr, "game_build_view: game/view is NULL\n");
        return;
    }

    if (player_id < 0 || player_id >= MAX_PLAYERS){
        fprintf(stderr, "game_build_view: invalid player_id %d\n", player_id);
        return;
    }

    memset(view, 0, sizeof(*view));
    view->my_id = player_id;

    const player_t *me    = &game->players[player_id];
    const player_t *other = &game->players[1 - player_id];

    strncpy(view->my_name, me->name, sizeof(view->my_name) - 1);
    strncpy(view->other_name, other->name, sizeof(view->other_name) - 1);

    view->my_hand_size = me->hand_size;
    for (int i = 0; i < me->hand_size && i < MAX_HAND_CARDS; i++){
        view->my_hand[i] = me->hand[i];
    }

    view->other_hand_size = other->hand_size;
    view->other_alive = other->alive;
    view->my_turn = (game->current_player == player_id);

    // see the future – doar pentru owner
    view->future_count = 0;
    if (game->future_owner == player_id && game->future_count > 0){
        view->future_count = game->future_count;
        for (int i = 0; i < game->future_count && i < MAX_FUTURE_CARDS; i++){
            view->future_cards[i] = game->future_cards[i];
        }
    }

    // ultima carte jucata
    if (game->discard_size > 0){
        view->has_discard = 1;
        view->top_discard = game->discard[game->discard_size - 1];
    }else{
        view->has_discard = 0;
    }

    // cate carti au mai ramas in deck
    const deck_t *d = &game->deck;
    view->deck_remaining = d->size - d->index;
}