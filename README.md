# Exploding Kittens – Simplified Version
## C / TCP Sockets / ncurses

This project implements a **simplified version of the Exploding Kittens game**, written in **C**, using:
- **client–server architecture**
- **TCP sockets** for communication
- **ncurses** for terminal-based user interface

The game is designed for **exactly 2 players** and runs entirely in the terminal.

---

## Build & Run

### Dependencies

The project is tested on Linux (or WSL).

```bash
sudo apt-get update
sudo apt-get install -y build-essential libncurses5-dev libncursesw5-dev
```

---

### Compile Server

```bash
gcc -Wall -pthread -o ek_server \
server/server.c \
common/cards.c \
common/game.c \
common/protocol.c
```

---

### Compile Client

```bash
gcc -Wall -o ek_client \
client/client_main.c \
client/client_ui_ncurses.c \
common/cards.c \
common/game.c \
common/protocol.c \
-lncurses
```

---

### Run

Start the server first:

```bash
./ek_server 5555
```

If no port is specified, the server uses `12345` by default.

Then start two clients:

```bash
./ek_client 127.0.0.1 5555 Alice
./ek_client 127.0.0.1 5555 Bob
```

---

## Project Structure

```txt
project/
├── server/
│   └── server.c
├── client/
│   ├── client_main.c
│   ├── client_ui_ncurses.c
│   └── client_ui_ncurses.h
├── common/
│   ├── protocol.h
│   ├── protocol.c
│   ├── cards.h
│   ├── cards.c
│   ├── game.h
│   └── game.c
└── comenzi.txt
```

---

## Client Controls (ncurses)

When it is your turn:
- `p` – play a card (enter the index from your hand)
- `d` – draw a card
- `q` – quit the game

When it is NOT your turn:
- only `q` is active

---

## Game Rules (Implemented)

### Setup

- The game starts automatically when 2 players are connected
- Each player receives:
  - 7 random cards
  - 1 **DEFUSE** card
- The deck contains:
  - `N - 1` **Exploding Kitten** cards (for 2 players → 1 EK)
  - all remaining cards
- The deck is shuffled

---

### Turn Flow

- Normally, the player must draw **1 card**
- Cards may be played before drawing
- The `DRAW` action ends the turn unless a special effect occurs

---

### Exploding Kitten

- When an **Exploding Kitten** is drawn:
  - if the player has a **DEFUSE**:
    - DEFUSE is consumed automatically
    - the player must choose where to place the EK back into the deck
  - if the player does NOT have a DEFUSE:
    - the player loses the game
    - the game ends when only one player remains alive

---

### EK Placement

- The position is relative to the remaining deck
- `0` = top of the deck
- `deck_size` = bottom of the deck

---

## Implemented Cards

### DEFUSE
- Cancels the effect of an Exploding Kitten card

### ATTACK
- Ends your turn without drawing
- The opponent must perform +2 mandatory draws

### SKIP
- Skips one mandatory draw

### SHUFFLE
- Shuffles the remaining deck

### FAVOR
- The opponent gives you a random card from their hand

### SEE THE FUTURE
- View up to the next 3 cards from the deck

### NOPE
- Cancels the opponent’s last cancelable action
- Implemented via snapshot restore

### CAT Cards
- No special effect (filler cards)

---

## Communication Protocol (Overview)

Client–server communication uses binary messages with:
- header (type + length)
- message-specific payload

Main message types:
- `MSG_JOIN`
- `MSG_WAIT`
- `MSG_MATCH`
- `MSG_VIEW`
- `MSG_PLAY_CARD`
- `MSG_DRAW`
- `MSG_NEED_EK`
- `MSG_PLACE_EK`
- `MSG_GAME_OVER`
- `MSG_ERROR`
- `MSG_QUIT`

The server periodically sends `MSG_VIEW` to both players to synchronize game state.

---

## Limitations

- Only **2 players**
- Simplified rules compared to the original game
- No cat-card combos
- Only one match at a time

---

## Project Purpose

Educational project demonstrating:
- C programming
- TCP socket communication
- client/server separation
- multiplayer game state management
- terminal-based UI with ncurses