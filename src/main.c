#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <poll.h>
#include <string.h>
#include <time.h>

#include "game.h"
#include "client.h"
#include "net.h"
#include "http.h"
#include "websocket.h"

#define TICK_RATE 30
#define TICK_MS (1000 / TICK_RATE)

long long now_ms(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return ts.tv_sec * 1000LL + ts.tv_nsec / 1000000;
}

static void remove_client(struct pollfd fds[], struct client clients[], int *nfds, int *i)
{
    close(fds[*i].fd);
    fds[*i] = fds[*nfds - 1];
    clients[*i] = clients[*nfds - 1];
    (*nfds)--;
    (*i)--;
}

static void add_client(struct pollfd fds[], int client_fd, struct client clients[], int *nfds)
{
    (*nfds)++;
    fds[*nfds - 1].fd = client_fd;
    fds[*nfds - 1].events = POLLIN;
    fds[*nfds - 1].revents = 0;
    clients[*nfds - 1] = (struct client){0};
}

static enum conn_action read_into_buffer(int fd, struct client *c)
{
    if (c->len >= sizeof(c->buf) - 1)
        return CLOSE_CONN;
    ssize_t bytes_read = recv(fd, &c->buf[c->len], sizeof(c->buf) - c->len - 1, 0);
    if (bytes_read == -1)
    {
        perror("recv");
        return CLOSE_CONN;
    }
    if (bytes_read == 0)
        return CLOSE_CONN;

    c->len += bytes_read;
    c->buf[c->len] = '\0';
    return KEEP_OPEN;
}

static enum conn_action handle_client(int fd, struct client *c)
{
    if (read_into_buffer(fd, c) == CLOSE_CONN)
        return CLOSE_CONN;
    if (c->is_websocket)
        return handle_websocket(fd, c);
    else
        return handle_http(fd, c);
}

int main()
{
    int server_fd = create_server_socket(8080);

    int nfds = 1;
    struct pollfd fds[MAX_FDS] = {0};
    struct client clients[MAX_FDS] = {0};
    fds[0].events = POLLIN;
    fds[0].fd = server_fd;

    long long next_tick = now_ms() + TICK_MS;
    while (1)
    {
        long long timeout = next_tick - now_ms();
        if (timeout < 0)
            timeout = 0;
        if (poll(fds, nfds, timeout) == -1)
        {
            perror("poll");
            exit(EXIT_FAILURE);
        }

        for (int i = 0; i < nfds; i++)
        {
            if (fds[i].revents & (POLLIN | POLLHUP | POLLERR))
            {
                if (i == 0)
                {
                    int client_fd = accept(server_fd, NULL, NULL);
                    if (client_fd == -1)
                    {
                        perror("accept");
                        continue;
                    }
                    if (nfds == MAX_FDS)
                    {
                        close(client_fd);
                        continue;
                    }
                    add_client(fds, client_fd, clients, &nfds);
                }
                else
                {
                    if (handle_client(fds[i].fd, &clients[i]) == CLOSE_CONN)
                        remove_client(fds, clients, &nfds, &i);
                }
            }
        }
        if (now_ms() >= next_tick)
        {
            game_tick(fds, clients, nfds);
            next_tick += TICK_MS;
        }
    }
}
