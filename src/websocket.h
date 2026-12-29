#pragma once

#include "client.h"

struct ws_frame
{
    int fin;
    int opcode;
    size_t payload_len;
    unsigned char *payload;
};

enum ws_opcode { WS_CONT = 0x0, WS_TEXT = 0x1, WS_BINARY = 0x2,
                 WS_CLOSE = 0x8, WS_PING = 0x9, WS_PONG = 0xA };

size_t ws_parse_frame(unsigned char *buf, size_t len, struct  ws_frame *f);
int ws_send(int fd, int opcode, const unsigned char *data, size_t len);
int websocket_accept(const char *key, char *out);
enum conn_action handle_websocket(int fd, struct client *c);