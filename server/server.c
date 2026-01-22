#include "../common/protocol.h"
#include "../common/game.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#include <pthread.h>

typedef struct {
    int  sock;
    char name[MAX_NAME_LEN];
} waiting_client_t;

typedef struct {
    int sock[2];
    char name[2][MAX_NAME_LEN];
    game_t game;
} session_t;

static pthread_mutex_t g_wait_mtx = PTHREAD_MUTEX_INITIALIZER;
static waiting_client_t g_waiting[128];
static int g_wait_count = 0;

static void close_safe(int fd) {
    if (fd >= 0){
        close(fd);
    }
}

static void broadcast_view(session_t *s) {
    for (int pid = 0; pid < 2; ++pid) {
        game_view_t view;
        game_build_view(&s->game, pid, &view);
        (void)proto_send_view(s->sock[pid], &view);
    }
}

static void *game_thread(void *arg) {
    session_t *s = (session_t *)arg;

    // init game
    game_init(&s->game, s->name[0], s->name[1]);

    // random start
    int start = rand() % 2;
    s->game.current_player = start;
    s->game.pending_draws[start] = 1;
    s->game.pending_draws[1 - start] = 0;

    // notify match
    (void)proto_send_match(s->sock[0], 0, s->name[1]);
    (void)proto_send_match(s->sock[1], 1, s->name[0]);

    broadcast_view(s);

    while (!game_is_over(&s->game)) {
        int cp = s->game.current_player;
        //int op = 1 - cp;

        proto_msg_t msg;
        if (proto_recv(s->sock[cp], &msg) != 0) {
            // disconnect => cp loses
            s->game.game_over = 1;
            s->game.players[cp].alive = 0;
            break;
        }

        // if EK pending, only PLACE_EK accepted
        if (s->game.pending_ek_valid && s->game.pending_ek_owner == cp) {
            if (msg.type != MSG_PLACE_EK) {
                proto_send_error(s->sock[cp], "Trebuie sa plasezi EK (PLACE_EK) inainte de alta actiune.");
                continue;
            }
        }

        if (msg.type == MSG_QUIT) {
            s->game.game_over = 1;
            s->game.players[cp].alive = 0;
            break;
        }

        if (msg.type == MSG_PLAY_CARD) {
            int32_t idx;
            if (proto_unpack_i32(&msg, &idx) != 0) {
                proto_send_error(s->sock[cp], "PLAY_CARD payload invalid.");
                continue;
            }

            int turn_finished = 0;
            int rc = game_play_card(&s->game, cp, (int)idx, &turn_finished);
            if (rc < 0) {
                proto_send_error(s->sock[cp], "Nu poti juca cartea (index invalid / stare invalida).");
                continue;
            }

            broadcast_view(s);
            continue;
        }

        if (msg.type == MSG_DRAW) {
            card_t drawn;
            int rc = game_draw_card(&s->game, cp, &drawn);

            if (rc < 0) {
                proto_send_error(s->sock[cp], "Nu poti trage carte acum.");
                continue;
            }

            // rc == 2 => EK defuzat, trebuie PLACE_EK
            if (rc == 2) {
                int remaining = s->game.deck.size - s->game.deck.index;
                proto_send_need_ek(s->sock[cp], remaining);
                broadcast_view(s);
                continue;
            }

            // rc == 1 => exploded and died, game_over
            broadcast_view(s);
            continue;
        }

        if (msg.type == MSG_PLACE_EK) {
            int32_t pos;
            if (proto_unpack_i32(&msg, &pos) != 0) {
                proto_send_error(s->sock[cp], "PLACE_EK payload invalid.");
                continue;
            }

            int rc = game_place_exploding(&s->game, cp, (int)pos);
            if (rc < 0) {
                proto_send_error(s->sock[cp], "Pozitie EK invalida sau nu exista EK pending.");
                continue;
            }

            broadcast_view(s);
            continue;
        }

        proto_send_error(s->sock[cp], "Comanda necunoscuta.");
    }

    // finish
    int winner = game_get_winner(&s->game);
    proto_send_game_over(s->sock[0], winner);
    proto_send_game_over(s->sock[1], winner);

    close_safe(s->sock[0]);
    close_safe(s->sock[1]);
    free(s);
    return NULL;
}

static int make_listen_socket(uint16_t port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0){
        return -1;
    }

    int yes = 1;
    setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes));

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        close(fd);
        return -1;
    }

    if (listen(fd, 16) < 0) {
        close(fd);
        return -1;
    }
    return fd;
}

int main(int argc, char **argv) {
    uint16_t port = 12345;
    if (argc >= 2){
        port = (uint16_t)atoi(argv[1]);
    }

    srand((unsigned)time(NULL));

    int lfd = make_listen_socket(port);
    if (lfd < 0) {
        fprintf(stderr, "Server: nu pot deschide portul %u (%s)\n", port, strerror(errno));
        return 1;
    }

    fprintf(stderr, "Server pornit pe port %u\n", port);

    while (1) {
        struct sockaddr_in cli;
        socklen_t clen = sizeof(cli);
        int cfd = accept(lfd, (struct sockaddr *)&cli, &clen);
        if (cfd < 0) {
            if (errno == EINTR){
                continue;
            }

            fprintf(stderr, "accept() error: %s\n", strerror(errno));
            continue;
        }

        // must receive JOIN first
        proto_msg_t m;
        if (proto_recv(cfd, &m) != 0 || m.type != MSG_JOIN) {
            proto_send_error(cfd, "Trebuie sa trimiti JOIN imediat dupa conectare.");
            close_safe(cfd);
            continue;
        }

        char name[MAX_NAME_LEN];
        memset(name, 0, sizeof(name));
        proto_unpack_name(&m, name, sizeof(name));
        if (name[0] == '\0'){
            strncpy(name, "Anon", sizeof(name) - 1);
        }

        pthread_mutex_lock(&g_wait_mtx);

        if (g_wait_count < (int)(sizeof(g_waiting) / sizeof(g_waiting[0]))) {
            g_waiting[g_wait_count].sock = cfd;
            strncpy(g_waiting[g_wait_count].name, name, sizeof(g_waiting[g_wait_count].name) - 1);
            g_wait_count++;

            proto_send_wait(cfd);

            if (g_wait_count >= 2) {
                // pop first 2
                waiting_client_t a = g_waiting[0];
                waiting_client_t b = g_waiting[1];

                // shift queue
                for (int i = 2; i < g_wait_count; i++){
                    g_waiting[i - 2] = g_waiting[i];
                }
                g_wait_count -= 2;

                session_t *s = (session_t *)calloc(1, sizeof(session_t));
                s->sock[0] = a.sock;
                s->sock[1] = b.sock;
                strncpy(s->name[0], a.name, sizeof(s->name[0]) - 1);
                strncpy(s->name[1], b.name, sizeof(s->name[1]) - 1);

                pthread_t th;
                pthread_create(&th, NULL, game_thread, s);
                pthread_detach(th);
            }
        } else {
            proto_send_error(cfd, "Server full (waiting queue).");
            close_safe(cfd);
        }

        pthread_mutex_unlock(&g_wait_mtx);
    }

    close_safe(lfd);
    return 0;
}