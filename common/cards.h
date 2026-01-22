#ifndef CARDS_H
#define CARDS_H

#include <stdint.h>
#define TOTAL_CARDS 40
#define MAX_DECK_CARDS 40

typedef enum{
    CARD_EXPLODING_KITTEN,
    CARD_DEFUSE,
    CARD_ATTACK,
    CARD_SKIP,
    CARD_FAVOR,
    CARD_SHUFFLE,
    CARD_SEE_THE_FUTURE,
    CARD_NOPE,
    CARD_TACOCAT,
    CARD_CATTERMELON,
    CARD_POTATO_CAT,
    CARD_BEARD_CAT,
    CARD_RAINBOW_CAT
}card_type_t;

typedef struct{
    card_type_t type;
}card_t;

typedef struct{
    card_t cards[MAX_DECK_CARDS];
    uint8_t size; //total de carti
    uint8_t index; // de unde sa tragem cartea
}deck_t;

//initializare pachet cu fiecare carte
void deck_init(deck_t *deck);

//amestecare
void deck_shuffle(deck_t *deck);

//pt a trege o carte din pacte
int deck_draw(deck_t *deck, card_t *out);

//functie de tets
const char *card_to_string(card_t c);

#endif