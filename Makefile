CC = gcc
CFLAGS = -Wall -Wextra
BUILD   = build

LIB_SRCS    = src/net.c src/http.c src/websocket.c src/sha1.c src/base64.c src/game.c
SERVER_SRCS = src/main.c $(LIB_SRCS)

SERVER_OBJS = $(SERVER_SRCS:%.c=$(BUILD)/%.o)

all: server

server: $(SERVER_OBJS)
	$(CC) $^ -o $@

$(BUILD)/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

run: server
	./server

clean:
	rm -rf $(BUILD) server

.PHONY: all run clean