#pragma once

int create_server_socket(int port);
int send_all(int fd, const char *data, size_t len);
