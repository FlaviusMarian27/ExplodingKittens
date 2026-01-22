#include "client_ui_ncurses.h"

#include <ncurses.h>
#include <stdlib.h>
#include <string.h>
#include "../common/cards.h"


void ui_init(void) {
    initscr();          // porneste ncurses
    cbreak();
    noecho();
    keypad(stdscr, TRUE);
    curs_set(0);        // ascunde cursorul

    if (has_colors()) {
        start_color();
        use_default_colors();

        // poti schimba culorile cum vrei
        init_pair(1, COLOR_RED,    -1); // Exploding, Attack
        init_pair(2, COLOR_GREEN,  -1); // Defuse
        init_pair(3, COLOR_YELLOW, -1); // Skip, Favor
        init_pair(4, COLOR_CYAN,   -1); // Shuffle, See the Future
        init_pair(5, COLOR_MAGENTA,-1); // Nope
        init_pair(6, COLOR_WHITE,  -1); // pisici / rest
    }
}

void ui_shutdown(void) {
    endwin();
}

// functii auxiliara
static int card_color_pair(card_type_t t) {
    switch (t) {
        case CARD_EXPLODING_KITTEN:
        case CARD_ATTACK:
            return 1; // rosu

        case CARD_DEFUSE:
            return 2; // verde

        case CARD_SKIP:
        case CARD_FAVOR:
            return 3; // galben

        case CARD_SHUFFLE:
        case CARD_SEE_THE_FUTURE:
            return 4; // cyan

        case CARD_NOPE:
            return 5; // mov

        case CARD_TACOCAT:
        case CARD_CATTERMELON:
        case CARD_POTATO_CAT:
        case CARD_BEARD_CAT:
        case CARD_RAINBOW_CAT:
        default:
            return 6; // alb
    }
}

static void ui_print_card_at(card_t c, int idx, int y, int x) {
    int pair = card_color_pair(c.type);

    if (has_colors()) {
        attron(COLOR_PAIR(pair));
    }

    if (idx >= 0) {
        mvprintw(y, x, "[%d] %s", idx, card_to_string(c));
    } else {
        mvprintw(y, x, "%s", card_to_string(c));
    }

    if (has_colors()) {
        attroff(COLOR_PAIR(pair));
    }
}


void ui_draw(const game_view_t *view, const char *status_line) {
    if (!view){
        return;
    }

    clear();

    int maxy, maxx;
    getmaxyx(stdscr, maxy, maxx);
    (void)maxx;

    // 1. header sus
    mvprintw(0, 0,
             "Tu: %s (ID %d)  |  Adversar: %s (%s)  |  Carti in pachet: %d",
             view->my_name,
             view->my_id,
             view->other_name,
             view->other_alive ? "VIU" : "MORT",
             view->deck_remaining);

    mvprintw(1, 0, "Randul tau: %s", view->my_turn ? "DA" : "NU");

    // 2. ultima carte jucata
    if (view->has_discard) {
        mvprintw(3, 0, "Ultima carte jucata: ");
        ui_print_card_at(view->top_discard, -1, 3, 24);
    } else {
        mvprintw(3, 0, "Ultima carte jucata: -");
    }

    // 3. info adversar
    mvprintw(5, 0, "Adversar: %s", view->other_name);
    mvprintw(6, 0, "  In viata: %s", view->other_alive ? "DA" : "NU");
    mvprintw(7, 0, "  Carti in mana: %d", view->other_hand_size);

    // 4. mana ta
    mvprintw(5, 35, "Mana ta (%d carti):", view->my_hand_size);
    int y = 6;
    for (int i = 0; i < view->my_hand_size && y < maxy - 4; ++i, ++y) {
        ui_print_card_at(view->my_hand[i], i, y, 37);
    }

    // 5. See the Future (daca e activ)
    if (view->future_count > 0) {
        mvprintw(5, 70, "See the Future (%d):", view->future_count);
        for (int i = 0; i < view->future_count && (6 + i) < maxy - 4; ++i) {
            ui_print_card_at(view->future_cards[i], i, 6 + i, 72);
        }
    } else {
        mvprintw(5, 70, "See the Future: -");
    }

    // 6. status jos
    if (status_line && status_line[0] != '\0') {
        mvprintw(maxy - 3, 0, "Status: %s", status_line);
    } else {
        mvprintw(maxy - 3, 0, "Status: -");
    }

    // 7. comenzi jos de tot
    if (view->my_turn) {
        mvprintw(maxy - 2, 0,
                 "Comenzi: p=joaca carte, d=trage carte, q=iesire");
    } else {
        mvprintw(maxy - 2, 0,
                 "Nu este randul tau. Asteapta. (q=iesire)");
    }

    refresh();
}

// --------------- citire comenzi simple ---------------
int ui_get_main_command(const game_view_t *view) {
    if (!view){
        return 'q';
    }

    int ch;
    while (1) {
        ch = getch();

        if (ch == 'q' || ch == 'Q') {
            return 'q';
        }

        if (!view->my_turn) {
            // daca nu e randul meu, ignor orice in afara de q
            continue;
        }

        if (ch == 'p' || ch == 'P') return 'p';
        if (ch == 'd' || ch == 'D') return 'd';

        // altceva: ignoram si asteptam din nou
    }
}

// ales index carte din mana
int ui_ask_hand_index(const game_view_t *view) {
    if (!view){
        return -1;
    }

    int maxy, maxx;
    getmaxyx(stdscr, maxy, maxx);
    (void)maxx;

    // linie input
    move(maxy - 1, 0);
    clrtoeol();
    mvprintw(maxy - 1, 0, "Alege indexul cartii din mana (ENTER pt anulare): ");
    refresh();

    echo();
    char buf[16];
    memset(buf, 0, sizeof(buf));
    getnstr(buf, sizeof(buf) - 1);
    noecho();

    if (buf[0] == '\0') {
        return -1; // userul a dat direct ENTER
    }

    int idx = atoi(buf);
    if (idx < 0 || idx >= view->my_hand_size) {
        // index invalid -> intoarcem -1
        return -1;
    }
    return idx;
}

// --------------- ales pozitie EK in deck ---------------

int ui_ask_ek_position(const game_view_t *view) {
    if (!view){
        return -1;
    }

    int maxy, maxx;
    getmaxyx(stdscr, maxy, maxx);
    (void)maxx;

    move(maxy - 4, 0);
    clrtoeol();
    mvprintw(maxy - 4, 0, "AI DEZAMORSAT UN EXPLODING KITTEN!");

    move(maxy - 3, 0);
    clrtoeol();
    mvprintw(maxy - 3, 0,
             "In pachet au ramas %d carti. 0 = chiar sus, %d = sub ultima carte.",
             view->deck_remaining, view->deck_remaining);

    move(maxy - 2, 0);
    clrtoeol();
    mvprintw(maxy - 2, 0, "Alege pozitia EK (ENTER pt anulare): ");
    refresh();

    echo();
    char buf[16];
    memset(buf, 0, sizeof(buf));
    getnstr(buf, sizeof(buf) - 1);
    noecho();

    if (buf[0] == '\0') {
        return -1;
    }

    int pos = atoi(buf);
    if (pos < 0) pos = 0;
    if (pos > view->deck_remaining) pos = view->deck_remaining;
    return pos;
}

// ecran GAME OVER
void ui_show_game_over(const game_view_t *view, int winner_id) {
    int maxy, maxx;
    getmaxyx(stdscr, maxy, maxx);
    (void)maxx;
    (void)maxy;

    clear();

    mvprintw(2, 2, "====== GAME OVER ======");

    if (!view) {
        mvprintw(4, 2, "Jocul s-a terminat.");
    } else {
        if (winner_id == view->my_id) {
            mvprintw(4, 2, "Ai CASTIGAT!");
        } else if (winner_id >= 0) {
            mvprintw(4, 2, "Ai PIERDUT! Castigatorul este jucatorul %d.", winner_id);
        } else {
            mvprintw(4, 2, "Game over, dar nu stim castigatorul (winner_id=%d)", winner_id);
        }
    }

    mvprintw(6, 2, "Apasa orice tasta pentru a iesi...");
    refresh();
    getch();
}
