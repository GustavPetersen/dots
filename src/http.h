#pragma once

#include "client.h"

void send_400(int fd);
void send_404(int fd);
void send_file(int fd, const char *filename, const char *content_type, const char *status);
enum conn_action handle_http(int fd, struct client *c);