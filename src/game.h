#pragma once

#include "client.h"

void game_tick(struct pollfd fds[], struct client clients[], int nfds);