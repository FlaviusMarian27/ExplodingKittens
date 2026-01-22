#include "../common/protocol.h"
#include "client_ui_ncurses.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

static int connect_to_server(const char *ip, uint16_t port) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
        fprintf(stderr, "socket() failed: %s\n", strerror(errno));
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_port   = htons(port);

    if (inet_pton(AF_INET, ip, &addr.sin_addr) != 1) {
        fprintf(stderr, "inet_pton() failed for ip=%s\n", ip);
        close(sock);
        return -1;
    }

    if (connect(sock, (struct sockaddr*)&addr, sizeof(addr)) < 0) {
        fprintf(stderr, "connect() failed: %s\n", strerror(errno));
        close(sock);
        return -1;
    }

    return sock;
}

static int send_i32_msg(int sock, uint16_t type, int32_t value) {
    int32_t net = htonl(value);
    return proto_send(sock, type, &net, (uint16_t)sizeof(net));
}

static void set_status(char *dst, size_t cap, const char *msg) {
    if (!dst || cap == 0){
        return;
    }

    if (!msg){
        msg = "";
    }

    strncpy(dst, msg, cap - 1);
    dst[cap - 1] = '\0';
}

typedef struct {
    int32_t my_id;
    char    other_name[MAX_NAME_LEN];
} match_info_t;

static int unpack_match(const proto_msg_t *m, match_info_t *out) {
    if (!m || !out){
        return -1;
    }

    // match_payload_t din protocol.c:
    // struct { int32_t my_id_net; char other_name[PROTO_NAME_LEN]; }
    if (m->len < (uint16_t)(sizeof(int32_t) + PROTO_NAME_LEN)){
        return -1;
    }

    int32_t net_id;
    memcpy(&net_id, m->payload, sizeof(net_id));
    out->my_id = ntohl(net_id);

    memset(out->other_name, 0, sizeof(out->other_name));
    memcpy(out->other_name, m->payload + sizeof(int32_t), PROTO_NAME_LEN);
    out->other_name[sizeof(out->other_name) - 1] = '\0';
    return 0;
}

int main(int argc, char **argv) {
    if (argc < 4) {
        fprintf(stderr, "Usage: %s <server_ip> <port> <name>\n", argv[0]);
        return 1;
    }

    const char *server_ip = argv[1];
    uint16_t port = (uint16_t)atoi(argv[2]);
    const char *name = argv[3];

    int sock = connect_to_server(server_ip, port);
    if (sock < 0){
        return 1;
    }

    ui_init();

    // Trimite JOIN
    if (proto_send_join(sock, name) != 0) {
        ui_shutdown();
        close(sock);
        fprintf(stderr, "Failed to send JOIN\n");
        return 1;
    }

    char status_line[256];
    set_status(status_line, sizeof(status_line), "Conectat. Astept server...");

    int have_view = 0;
    game_view_t view;
    memset(&view, 0, sizeof(view));

    match_info_t match;
    match.my_id = -1;
    memset(match.other_name, 0, sizeof(match.other_name));

    int running = 1;
    int winner_id = -1;

    while (running) {
        // Cand NU e randul meu sau NU am view, astept mesaje de la server
        while (running && (!have_view || !view.my_turn)) {
            proto_msg_t msg;
            if (proto_recv(sock, &msg) != 0) {
                set_status(status_line, sizeof(status_line), "Server disconnect.");
                running = 0;
                break;
            }

            switch (msg.type) {
                case MSG_WAIT:
                    set_status(status_line, sizeof(status_line), "Astept adversar...");
                    if (have_view){
                        ui_draw(&view, status_line);
                    }
                    break;

                case MSG_MATCH: {
                    if (unpack_match(&msg, &match) == 0) {
                        char buf[256];
                        snprintf(buf, sizeof(buf), "Meci gasit! Tu esti ID %d, adversar: %s",
                                 (int)match.my_id, match.other_name);
                        set_status(status_line, sizeof(status_line), buf);
                    } else {
                        set_status(status_line, sizeof(status_line), "MATCH payload invalid.");
                    }
                    if (have_view){
                        ui_draw(&view, status_line);
                    }
                }
                break;

                case MSG_VIEW:{
                        if (msg.len == sizeof(game_view_t)) {
                            memcpy(&view, msg.payload, sizeof(game_view_t));
                            have_view = 1;
                            ui_draw(&view, status_line);
                        } else {
                            set_status(status_line, sizeof(status_line), "VIEW size mismatch.");
                            if (have_view){
                                ui_draw(&view, status_line);
                            }
                        }
                }break;

                case MSG_NEED_EK: {
                    // server zice: trebuie sa alegi pozitia EK
                    int32_t remaining = 0;
                    if (proto_unpack_i32(&msg, &remaining) != 0) {
                        set_status(status_line, sizeof(status_line), "NEED_EK payload invalid.");
                        if (have_view){
                            ui_draw(&view, status_line);
                        }
                        break;
                    }

                    // daca nu avem view inca, construim unul minimal (rare)
                    game_view_t tmp;
                    if (!have_view) {
                        memset(&tmp, 0, sizeof(tmp));
                        tmp.deck_remaining = (int)remaining;
                        tmp.my_turn = 1;
                    } else {
                        tmp = view;
                        tmp.deck_remaining = (int)remaining;
                    }

                    ui_draw(&tmp, "Trebuie sa plasezi Exploding Kitten inapoi in pachet.");
                    int pos = ui_ask_ek_position(&tmp);
                    if (pos < 0) pos = 0;

                    if (send_i32_msg(sock, MSG_PLACE_EK, pos) != 0) {
                        set_status(status_line, sizeof(status_line), "Eroare la trimitere PLACE_EK.");
                        if (have_view){
                            ui_draw(&view, status_line);
                        }
                    } else {
                        set_status(status_line, sizeof(status_line), "PLACE_EK trimis.");
                    }
                } break;

                case MSG_GAME_OVER:{
                        if (proto_unpack_i32(&msg, &winner_id) != 0){
                            winner_id = -1;
                        }

                        if (have_view){
                            ui_draw(&view, "GAME OVER primit de la server.");
                        }

                        if (have_view) {
                            ui_show_game_over(&view, winner_id);
                        } else {
                            ui_show_game_over(NULL, winner_id);
                        }

                        running = 0;
                }break;

                case MSG_ERROR: {
                    char errbuf[PROTO_TEXT_LEN + 1];
                    memset(errbuf, 0, sizeof(errbuf));
                    proto_unpack_name(&msg, errbuf, sizeof(errbuf));
                    set_status(status_line, sizeof(status_line), errbuf);
                    if (have_view){
                        ui_draw(&view, status_line);
                    }
                } break;

                default:
                    set_status(status_line, sizeof(status_line), "Mesaj necunoscut de la server.");
                    if (have_view){
                        ui_draw(&view, status_line);
                    }
                    break;
            }
        }

        if (!running){
            break;
        }

        if (!have_view){
            continue;
        }

        // Acum e randul meu
        ui_draw(&view, status_line);
        int cmd = ui_get_main_command(&view);

        if (cmd == 'q') {
            proto_send_quit(sock);
            running = 0;
            break;
        }

        if (cmd == 'd') {
            if (proto_send(sock, MSG_DRAW, NULL, 0) != 0) {
                set_status(status_line, sizeof(status_line), "Eroare la trimitere DRAW.");
            } else {
                set_status(status_line, sizeof(status_line), "DRAW trimis.");
            }
            // dupa comanda, asteptam serverul sa trimita VIEW/NEED_EK/etc
            view.my_turn = 0; // fortam loop-ul sa intre iar pe recv
            continue;
        }

        if (cmd == 'p') {
            int idx = ui_ask_hand_index(&view);
            if (idx < 0) {
                set_status(status_line, sizeof(status_line), "Anulat.");
                continue;
            }

            if (send_i32_msg(sock, MSG_PLAY_CARD, idx) != 0) {
                set_status(status_line, sizeof(status_line), "Eroare la trimitere PLAY_CARD.");
            } else {
                set_status(status_line, sizeof(status_line), "PLAY_CARD trimis.");
            }

            // asteptam raspunsurile serverului
            view.my_turn = 0;
            continue;
        }

        // orice altceva: ignore
    }

    ui_shutdown();
    close(sock);
    return 0;
}