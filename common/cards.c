#include "cards.h"
#include <stdlib.h>
#include <time.h>

static void swap_cards(card_t *c1, card_t *c2) {
    card_t aux = *c1;
    *c1 = *c2;
    *c2 = aux;
}

static void random_swap(deck_t *deck, uint8_t cards_in_deck, uint8_t starting_index) {
    int i = rand() % (cards_in_deck - starting_index) + starting_index;
    int j = rand() % (cards_in_deck - starting_index) + starting_index;
    if (i == j) {
        return;
    }
    swap_cards(&deck->cards[i], &deck->cards[j]);
}

static void random_shuffle(deck_t *deck, uint8_t cards_in_deck, uint8_t starting_index) {
    uint8_t amount   = cards_in_deck - starting_index;
    int     processed = 0;
    while (processed++ <= amount) {
        random_swap(deck, cards_in_deck, starting_index);
    }
}

static void start_end_shuffle(deck_t *deck, uint8_t cards_in_deck, uint8_t starting_index) {
    int i = starting_index;
    int j = cards_in_deck - 1;
    while (i < j) {
        swap_cards(&deck->cards[i], &deck->cards[j]);
        i++;
        j--;
    }
}

void deck_init(deck_t *deck){
    if (!deck){
        return;
    }

    deck->size = 0;
    deck->index = 0;
    int i = 0;

    /*
    4xEK, 6xDefuse, 4xAttack, 4xSkip, 4xFavor, 4xShuffle, 5xSeeTheFuture, 5xNope, 4xPisici
    */

    //4xEK
    for (int k = 0; k < 4; k++){
        deck->cards[i++].type = CARD_EXPLODING_KITTEN;
    }

    //6xDefuse
    for (int k = 0; k < 6; k++){
        deck->cards[i++].type = CARD_DEFUSE;
    }

    //4xAttack
    for (int k = 0; k < 4; k++){
        deck->cards[i++].type = CARD_ATTACK;
    }

    //4xSkip
    for (int k = 0; k < 4; k++){
        deck->cards[i++].type = CARD_SKIP;
    }

    //4xFavor
    for (int k = 0; k < 4; k++){
        deck->cards[i++].type = CARD_FAVOR;
    }

    //4xShuffle
    for (int k = 0; k < 4; k++){
        deck->cards[i++].type = CARD_SHUFFLE;
    }

    //5xSeeTheFuture
    for (int k = 0; k < 5; k++){
        deck->cards[i++].type = CARD_SEE_THE_FUTURE;
    }

    //5xNope
    for (int k = 0; k < 5; k++){
        deck->cards[i++].type = CARD_NOPE;
    }

    //4xPisici
    deck->cards[i++].type = CARD_TACOCAT;
    deck->cards[i++].type = CARD_CATTERMELON;
    deck->cards[i++].type = CARD_POTATO_CAT;
    deck->cards[i++].type = CARD_BEARD_CAT;

    deck->cards[i++].type = CARD_TACOCAT;
    deck->cards[i++].type = CARD_CATTERMELON;
    deck->cards[i++].type = CARD_POTATO_CAT;
    deck->cards[i++].type = CARD_BEARD_CAT;

    deck->cards[i++].type = CARD_TACOCAT;
    deck->cards[i++].type = CARD_CATTERMELON;
    deck->cards[i++].type = CARD_POTATO_CAT;
    deck->cards[i++].type = CARD_BEARD_CAT;

    deck->size = (uint8_t) i;
    if (deck->size > MAX_DECK_CARDS){
        deck->size = MAX_DECK_CARDS;
    }
}

void deck_shuffle(deck_t *deck){
    if (deck == NULL || deck->size == 0){
        return;
    }

    uint8_t cards_in_deck = deck->size;
    uint8_t starting_index = deck->index;

    random_shuffle(deck, cards_in_deck, starting_index);
    start_end_shuffle(deck, cards_in_deck, starting_index);
}

int deck_draw(deck_t *deck, card_t *out){
    if (deck == NULL || out == NULL){
        return 0;
    }

    if (deck->index >= deck->size){
        return 0;
    }

    *out = deck->cards[deck->index];
    deck->index++;

    return 1;
}

const char *card_to_string(card_t c) {
    switch (c.type) {
        case CARD_EXPLODING_KITTEN:
            return "Exploding Kitten";

        case CARD_DEFUSE:
            return "Defuse";

        case CARD_ATTACK:
            return "Attack";

        case CARD_SKIP:
            return "Skip";

        case CARD_FAVOR:
            return "Favor";

        case CARD_SHUFFLE:
            return "Shuffle";

        case CARD_SEE_THE_FUTURE:
            return "See the Future";

        case CARD_NOPE:
            return "Nope";

        case CARD_TACOCAT:
            return "Tacocat";

        case CARD_CATTERMELON:
            return "Cattermelon";

        case CARD_POTATO_CAT:
            return "Potato Cat";

        case CARD_BEARD_CAT:
            return "Beard Cat";

        case CARD_RAINBOW_CAT:
            return "Rainbow Cat";

        default:
            return "Unknown";
    }
}