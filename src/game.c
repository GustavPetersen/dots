#include <poll.h>

#include "game.h"
#include "client.h"
#include "websocket.h"

#define SPEED 5

void game_tick(struct pollfd fds[], struct client clients[], int nfds)
{
    for (int i = 1; i < nfds; i++)
    {
        struct client *c = &clients[i];
        if (!c->is_websocket)
            continue;

        if (c->keys & 1)
            c->y -= SPEED;
        else if (c->keys & 2)
            c->y += SPEED;
        else if (c->keys & 4)
            c->x -= SPEED;
        else if (c->keys & 8)
            c->x += SPEED;

        if (c->x < 0)
            c->x = 0;
        else if (c->x > 800)
            c->x = 800;

        if (c->y < 0)
            c->y = 0;
        else if (c->y > 600)
            c->x = 600;
    }
    unsigned char msg[2 + 5 * MAX_FDS];
    int count = 0;
    msg[0] = 0x02;
    for (int i = 1; i < nfds; i++)
    {
        struct client *c = &clients[i];
        if (!c->is_websocket)
            continue;

        unsigned char *p = msg + 2 + count * 5;
        p[0] = c->id;
        p[1] = c->x >> 8;
        p[2] = c->x & 0xFF;
        p[3] = c->y >> 8;
        p[4] = c->y & 0xFF;
        count++;
    }
    msg[1] = count;

    for (int i = 1; i < nfds; i++)
    {
        struct client *c = &clients[i];
        if (!c->is_websocket)
            continue;
        ws_send(fds[i].fd, 0x2, msg, 2 + count * 5);
    }
}