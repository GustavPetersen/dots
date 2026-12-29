#include <stdio.h>
#include <string.h>
#include <stddef.h>

#include "http.h"
#include "net.h"
#include "websocket.h"

void send_400(int fd)
{
    const char *msg = "HTTP/1.1 400 Bad Request\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    send_all(fd, msg, strlen(msg));
}

void send_404(int fd)
{
    const char *msg = "HTTP/1.1 404 Not Found\r\nContent-Length: 0\r\nConnection: close\r\n\r\n";
    send_all(fd, msg, strlen(msg));
}

void send_file(int fd, const char *filename, const char *content_type, const char *status)
{
    int ok = 0;
    FILE *file = NULL;
    void *buffer = NULL;

    file = fopen(filename, "rb");
    if (file == NULL)
    {
        perror("fopen");
        goto cleanup;
    }

    if (fseek(file, 0, SEEK_END) == -1)
    {
        perror("fseek");
        goto cleanup;
    }

    long file_size = ftell(file);
    if (file_size == -1)
    {
        perror("ftell");
        goto cleanup;
    }
    rewind(file);

    buffer = malloc(file_size);
    if (buffer == NULL)
    {
        perror("malloc");
        goto cleanup;
    }

    size_t read_size = fread(buffer, 1, file_size, file);
    if ((long)read_size != file_size)
    {
        fprintf(stderr, "fread: read %zu of %ld bytes from %s\n", read_size, file_size, filename);
        goto cleanup;
    }

    char header[512];
    int header_size = snprintf(header, sizeof(header), "http/1.1 %s\r\ncontent-type: %s\r\ncontent-length: %ld\r\nconnection: close\r\n\r\n", status, content_type, file_size);
    if (header_size < 0 || header_size >= (int)sizeof(header))
    {
        fprintf(stderr, "snprintf: header too long or encoding error (%d)\n", header_size);
        goto cleanup;
    }

    if (send_all(fd, header, header_size) == -1)
        goto cleanup;
    if (send_all(fd, buffer, file_size) == -1)
        goto cleanup;
    ok = 1;

cleanup:
    free(buffer);
    if (file)
        fclose(file);
    if (!ok)
        send_404(fd);
}

int new_player_id(void)
{
    static int next_id = 0;
    return next_id++;
}

enum conn_action handle_http(int fd, struct client *c)
{
    if (!strstr(c->buf, "\r\n\r\n"))
        return KEEP_OPEN;
    if (strstr(c->buf, "Upgrade: websocket"))
    {
        char *start = strstr(c->buf, "Sec-WebSocket-Key:");
        if (start == NULL)
        {
            send_400(fd);
            return CLOSE_CONN;
        }
        start += strlen("Sec-WebSocket-Key:");
        while (*start == ' ')
            start += 1;
        char *end = strstr(start, "\r\n");
        if (end == NULL)
        {
            send_400(fd);
            return CLOSE_CONN;
        }
        ptrdiff_t length = end - start;

        char key[64];
        if ((size_t)length >= sizeof(key) || length == 0)
        {
            send_400(fd);
            return CLOSE_CONN;
        }
        memcpy(key, start, length);
        key[length] = '\0';

        char accept[29];
        if (websocket_accept(key, accept) == 1)
            return CLOSE_CONN;

        char header[512];
        int header_size = snprintf(header, sizeof(header), "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: %s\r\n\r\n", accept);
        if (send_all(fd, header, header_size) == -1)
        {
            return CLOSE_CONN;
        }
        c->is_websocket = 1;
        c->len = 0;
        c->id = new_player_id();
        c->x = 400;
        c->y = 300;
        unsigned char welcome[2] = {0x01, (unsigned char)c->id};
        if (ws_send(fd, 0x2, welcome, sizeof(welcome)) == -1)
            return CLOSE_CONN;
        return KEEP_OPEN;
    }
    char method[16], path[256];
    if (sscanf(c->buf, "%15s %255s", method, path) != 2)
        return CLOSE_CONN;
    if (strcmp("GET", method) == 0 && strcmp("/", path) == 0)
    {
        send_file(fd, "public/index.html", "text/html", "200 OK");
        return CLOSE_CONN;
    }
    send_404(fd);
    return CLOSE_CONN;
}
