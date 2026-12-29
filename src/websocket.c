#include <stdio.h>
#include <string.h>

#include "websocket.h"
#include "net.h"
#include "sha1.h"
#include "base64.h"

static const char MAGIC_STRING[] = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";

size_t ws_parse_frame(unsigned char *buf, size_t len, struct ws_frame *f)
{
    if (len < 2)
    {
        return 0;
    }
    int fin = buf[0] >> 7;
    int opcode = buf[0] & 0x0F;
    int masked = buf[1] >> 7;
    size_t payload_len = buf[1] & 0x7F;

    size_t pos = 2;
    if (payload_len == 126)
    {
        if (len < pos + 2)
            return 0;
        payload_len = ((size_t)buf[pos] << 8) | buf[pos + 1];
        pos += 2;
    }
    else if (payload_len == 127)
        return -1;
    if (!masked)
        return -1;
    if (len < pos + 4)
        return 0;

    unsigned char *mask = buf + pos;
    pos += 4;

    if (len < pos + payload_len)
        return 0;

    unsigned char *payload = buf + pos;
    for (size_t i = 0; i < payload_len; i++)
    {
        payload[i] ^= mask[i % 4];
    }
    f->payload = payload;
    f->payload_len = payload_len;
    f->fin = fin;
    f->opcode = opcode;
    return pos + payload_len;
}

int ws_send(int fd, int opcode, const unsigned char *data, size_t len)
{
    unsigned char header[4];
    size_t header_len;

    header[0] = 0x80 | (opcode & 0x0F);
    if (len < 126)
    {
        header[1] = len;
        header_len = 2;
    }
    else if (len <= 65535)
    {
        header[1] = 126;
        header[2] = len >> 8;
        header[3] = len & 0xFF;
        header_len = 4;
    }
    else
        return -1;
    if (send_all(fd, (const char *)header, header_len) == -1)
        return -1;

    if (len > 0)
    {
        if (send_all(fd, (const char *)data, len) == -1)
            return -1;
    }
    return 0;
}

int websocket_accept(const char *key, char *out)
{
    char combined[128];

    int combined_length = snprintf(combined, sizeof(combined), "%s%s", key, MAGIC_STRING);
    if (combined_length < 0 || combined_length >= (int)sizeof(combined))
        return 1;

    unsigned char hash[20];
    sha1((const unsigned char *)combined, combined_length, hash);
    base64_encode(hash, 20, out);
    return 0;
}

enum conn_action handle_websocket(int fd, struct client *c)
{
    struct ws_frame f = {0};
    while (1)
    {
        ssize_t n = ws_parse_frame((unsigned char *)c->buf, c->len, &f);
        if (n == 0)
            return KEEP_OPEN;
        if (n == -1)
            return CLOSE_CONN;
        if (!f.fin)
            return CLOSE_CONN;

        switch (f.opcode)
        {
        case WS_TEXT:
            if (ws_send(fd, WS_TEXT, f.payload, f.payload_len) == -1)
                return CLOSE_CONN;
            break;
        case WS_CLOSE:
            ws_send(fd, WS_CLOSE, NULL, 0);
            return CLOSE_CONN;
        case WS_PING:
            if (ws_send(fd, WS_PONG, f.payload, f.payload_len) == -1)
                return CLOSE_CONN;
            break;
        case WS_PONG:
            break;
        case WS_BINARY:
            if (f.payload_len == 1)
                c->keys = f.payload[0];
            break;
        default:
            return CLOSE_CONN;
        }

        memmove(c->buf, c->buf + (size_t)n, c->len - (size_t)n);
        c->len -= n;
    }
}