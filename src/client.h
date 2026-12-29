#pragma once

#include <stdlib.h>

#define MAX_FDS 20

enum conn_action
{
    KEEP_OPEN,
    CLOSE_CONN
};

struct client
{
    char buf[4096];
    size_t len;
    int is_websocket;
    int id;
    int x, y;
    unsigned char keys;
};
