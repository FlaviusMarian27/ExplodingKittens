#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stddef.h>

#include "game.h"   // game_view_t, MAX_NAME_LEN

// limite protocol
#define PROTO_NAME_LEN    64
#define PROTO_TEXT_LEN    128
#define PROTO_MAX_PAYLOAD 4096

// tipuri mesaje
typedef enum {
    MSG_JOIN = 1,       // client -> server: name
    MSG_WAIT,           // server -> client: fara payload (esti in coada)
    MSG_MATCH,          // server -> client: my_id + opponent name
    MSG_VIEW,           // server -> client: game_view_t
    MSG_PLAY_CARD,      // client -> server: int32 index
    MSG_DRAW,           // client -> server: fara payload
    MSG_PLACE_EK,       // client -> server: int32 pos
    MSG_NEED_EK,        // server -> client: int32 remaining (cat mai e in deck)
    MSG_ERROR,          // server -> client: text
    MSG_GAME_OVER,      // server -> client: int32 winner_id
    MSG_QUIT            // client -> server: fara payload
} msg_type_t;

// header fix
typedef struct {
    uint32_t len;   // payload bytes
    uint16_t type;  // msg_type_t
    uint16_t pad;   // 0
} msg_hdr_t;

// mesaj complet
typedef struct {
    msg_type_t type;
    uint32_t   len;
    uint8_t    payload[PROTO_MAX_PAYLOAD];
} proto_msg_t;

// low-level
int send_all(int sock, const void *buf, size_t len);
int recv_all(int sock, void *buf, size_t len);

// generic
int proto_send(int sock, msg_type_t type, const void *payload, uint32_t len);
int proto_recv(int sock, proto_msg_t *out);

// pack/unpack simple
int proto_pack_i32(uint8_t out[4], int32_t v);
int proto_unpack_i32(const proto_msg_t *m, int32_t *v_out);
int proto_unpack_name(const proto_msg_t *m, char *name_out, size_t maxlen);

// helpers folosite de server/client
int proto_send_join(int sock, const char *name);
int proto_send_wait(int sock);
int proto_send_match(int sock, int my_id, const char *opp_name);
int proto_send_view(int sock, const game_view_t *view);
int proto_send_need_ek(int sock, int remaining);
int proto_send_error(int sock, const char *text);
int proto_send_game_over(int sock, int winner_id);
int proto_send_quit(int sock);

#endif
