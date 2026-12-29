# dots 

A multiplayer browser game where the server is hand-written C, all the way down to the raw socket. You press an arrow key, and a C program I wrote moves your dot on everyone's screen. That's the whole game. It's beautiful.

![two browser tabs, each dot moving in both](assets/demo.gif)

## Run it

```bash
make run
```

Open `http://localhost:8080` in two tabs. Move with the arrow keys.

## Stuff I wrote instead of using a library

- 🔌 a TCP server with raw sockets and `poll()`, no threads
- 📄 an HTTP server (it serves one page, but it serves it *well*)
- 🔐 SHA-1 and base64, because the WebSocket handshake demands a hash and I refused help
- 📦 the WebSocket protocol: frames, masking, ping/pong, the works
- ⏱️ a 30-tick game loop that runs on `poll()` timeouts
- 💾 my own binary protocol, because JSON parsers are for people with free time

## How it works

```
you press ← → server moves you 30×/sec
```

The server decides where everyone is. Browsers only say which keys are held, so no teleport cheats.

## Known limits

20 players max. Player 256 becomes player 0 again. That's fine dw.