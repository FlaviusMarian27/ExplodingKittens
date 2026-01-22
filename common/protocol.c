#include "protocol.h"

#include <string.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int send_all(int sock, const void *buf, size_t len) {
    const uint8_t *p = (const uint8_t *)buf;
    size_t off = 0;
    while (off < len) {
        ssize_t rc = send(sock, p + off, len - off, 0);
        if (rc < 0) {
            if (errno == EINTR){
                continue;
            }

            return -1;
        }

        if (rc == 0){
            return -1;
        }
        off += (size_t)rc;
    }
    return 0;
}

int recv_all(int sock, void *buf, size_t len) {
    uint8_t *p = (uint8_t *)buf;
    size_t off = 0;
    while (off < len) {
        ssize_t rc = recv(sock, p + off, len - off, 0);
        if (rc < 0) {
            if (errno == EINTR){
                continue;
            }

            return -1;
        }
        if (rc == 0){
            return -1;
        }

        off += (size_t)rc;
    }
    return 0;
}

// ---------------- generic ----------------

int proto_send(int sock, msg_type_t type, const void *payload, uint32_t len) {
    msg_hdr_t h;
    h.len  = htonl(len);
    h.type = htons((uint16_t)type);
    h.pad  = 0;

    if (send_all(sock, &h, sizeof(h)) != 0){
        return -1;
    }

    if (len > 0 && payload) {
        if (send_all(sock, payload, len) != 0){
            return -1;
        }
    }
    return 0;
}

int proto_recv(int sock, proto_msg_t *out) {
    if (!out){
        return -1;
    }

    msg_hdr_t h;
    if (recv_all(sock, &h, sizeof(h)) != 0){
        return -1;
    }

    uint32_t len  = ntohl(h.len);
    uint16_t type = ntohs(h.type);

    if (len > PROTO_MAX_PAYLOAD) {
        // consumam ce vine ca sa nu stricam stream-ul
        uint8_t tmp[256];
        uint32_t left = len;
        while (left) {
            uint32_t chunk;

            if (left > sizeof(tmp)) {
                chunk = (uint32_t)sizeof(tmp);
            } else {
                chunk = left;
            }

            if (recv_all(sock, tmp, chunk) != 0){
                return -1;
            }

            left -= chunk;
        }
        return -2; // payload too big
    }

    out->type = (msg_type_t)type;
    out->len  = len;

    if (len > 0) {
        if (recv_all(sock, out->payload, len) != 0){
            return -1;
        }
    }
    return 0;
}

//pack/unpack
int proto_pack_i32(uint8_t out[4], int32_t v) {
    if (!out){
        return -1;
    }

    uint32_t nv = htonl((uint32_t)v);
    memcpy(out, &nv, 4);
    return 0;
}

int proto_unpack_i32(const proto_msg_t *m, int32_t *v_out) {
    if (!m || !v_out){
        return -1;
    }

    if (m->len != 4){
        return -2;
    }

    uint32_t nv;
    memcpy(&nv, m->payload, 4);
    *v_out = (int32_t)ntohl(nv);
    return 0;
}

int proto_unpack_name(const proto_msg_t *m, char *name_out, size_t maxlen) {
    if (!m || !name_out || maxlen == 0){
        return -1;
    }

    size_t n = m->len;
    if (n >= maxlen){
        n = maxlen - 1;
    }

    memcpy(name_out, m->payload, n);
    name_out[n] = '\0';
    return 0;
}

// helpers
int proto_send_join(int sock, const char *name) {
    char buf[PROTO_NAME_LEN];
    memset(buf, 0, sizeof(buf));
    if (name){
        strncpy(buf, name, sizeof(buf) - 1);
    }

    return proto_send(sock, MSG_JOIN, buf, (uint32_t)sizeof(buf));
}

int proto_send_wait(int sock) {
    return proto_send(sock, MSG_WAIT, NULL, 0);
}

typedef struct {
    int32_t my_id;               // network order in payload
    char    opp[PROTO_NAME_LEN]; // 0-terminated
} match_payload_t;

int proto_send_match(int sock, int my_id, const char *opp_name) {
    match_payload_t p;
    memset(&p, 0, sizeof(p));

    uint32_t mid = htonl((uint32_t)my_id);
    memcpy(&p.my_id, &mid, 4);

    if (opp_name){
        strncpy(p.opp, opp_name, sizeof(p.opp) - 1);
    }

    return proto_send(sock, MSG_MATCH, &p, (uint32_t)sizeof(p));
}

int proto_send_view(int sock, const game_view_t *view) {
    if (!view){
        return -1;
    }

    return proto_send(sock, MSG_VIEW, view, (uint32_t)sizeof(*view));
}

int proto_send_need_ek(int sock, int remaining) {
    uint32_t nv = htonl((uint32_t)remaining);
    return proto_send(sock, MSG_NEED_EK, &nv, 4);
}

int proto_send_error(int sock, const char *text) {
    char buf[PROTO_TEXT_LEN];
    memset(buf, 0, sizeof(buf));
    if (text){
        strncpy(buf, text, sizeof(buf) - 1);
    }

    return proto_send(sock, MSG_ERROR, buf, (uint32_t)sizeof(buf));
}

int proto_send_game_over(int sock, int winner_id) {
    uint32_t nv = htonl((uint32_t)winner_id);
    return proto_send(sock, MSG_GAME_OVER, &nv, 4);
}

int proto_send_quit(int sock) {
    return proto_send(sock, MSG_QUIT, NULL, 0);
}
