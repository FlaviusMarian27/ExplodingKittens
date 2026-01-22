#ifndef CLIENT_UI_NCURSES_H
#define CLIENT_UI_NCURSES_H

#include "../common/game.h"

// porneste / opreste ncurses
void ui_init(void);
void ui_shutdown(void);

// deseneaza toatA tablaa in functie de view + status (mesaj jos)
void ui_draw(const game_view_t *view, const char *status_line);

// citeste comanda principala de la user
// cand e randul lui: p = play, d = draw, q = quit
// cand nU e randul lui: doar q are sens, restul le poti ignora
int ui_get_main_command(const game_view_t *view);

// cere indexul unei carti din mana (pentru PLAY_CARD)
// -1 daca userul renunta (ex: ENTER gol)
int ui_ask_hand_index(const game_view_t *view);

// cere pozitia unde sa puna Exploding Kitten (0..deck_remaining)
// intoarce -1 dacă userul renunta
int ui_ask_ek_position(const game_view_t *view);

// afiseaza ecranul de GAME OVER
void ui_show_game_over(const game_view_t *view, int winner_id);

#endif
