# Exploding Kittens – variantă simplificată
## C / TCP Sockets / ncurses

Acest proiect implementează o versiune simplificată a jocului **Exploding Kittens**, scrisă în **C**, folosind:
- arhitectură **client–server**
- comunicare prin **TCP sockets**
- interfață text în terminal cu **ncurses**

Jocul este gândit pentru **exact 2 jucători** și rulează complet în terminal.

---

## Build & Run

### Dependențe

Proiectul este testat pe Linux (sau WSL).

```bash
sudo apt-get update
sudo apt-get install -y build-essential libncurses5-dev libncursesw5-dev
```

---

### Compilare server

```bash
gcc -Wall -pthread -o ek_server \
server/server.c \
common/cards.c \
common/game.c \
common/protocol.c
```

---

### Compilare client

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

### Rulare

Pornește mai întâi serverul:

```bash
./ek_server 5555
```

Dacă nu specifici portul, serverul folosește `12345` implicit.

Pornește apoi doi clienți:

```bash
./ek_client 127.0.0.1 5555 Ana
./ek_client 127.0.0.1 5555 Mihai
```

---

## Structura proiectului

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

## Controale client (ncurses)

Când este rândul tău:
- `p` – joacă o carte (introduci indexul din mână)
- `d` – trage o carte
- `q` – ieșire din joc

Când nu este rândul tău:
- doar `q` este activ

---

## Regulile jocului (implementate)

### Setup

- Jocul pornește automat când sunt conectați 2 jucători
- Fiecare jucător primește:
  - 7 cărți random
  - 1 carte **DEFUSE**
- În pachet se adaugă:
  - `N - 1` cărți **Exploding Kitten** (pentru 2 jucători → 1 EK)
  - restul cărților
- Pachetul este amestecat

---

### Fluxul unei ture

- În mod normal, jucătorul trebuie să tragă **1 carte**
- Poate juca cărți înainte de tragere
- Acțiunea `DRAW` finalizează tura, dacă nu apar efecte speciale

---

### Exploding Kitten

- Dacă tragi **Exploding Kitten**:
  - dacă ai **DEFUSE**:
    - DEFUSE se consumă automat
    - trebuie să alegi poziția unde pui EK înapoi în pachet
  - dacă NU ai DEFUSE:
    - pierzi jocul
    - jocul se termină când rămâne un singur jucător în viață

---

### Poziționarea EK

- Poziția este relativă la pachetul rămas
- `0` = chiar sus
- `deck_size` = sub ultima carte

---

## Cărți implementate

### DEFUSE
- Anulează efectul unei cărți Exploding Kitten

### ATTACK
- Îți termină tura fără tragere
- Adversarul primește +2 trageri obligatorii

### SKIP
- Sari peste o tragere obligatorie

### SHUFFLE
- Amestecă pachetul rămas

### FAVOR
- Adversarul îți dă o carte random din mână

### SEE THE FUTURE
- Vezi următoarele până la 3 cărți din pachet

### NOPE
- Anulează ultima acțiune anulabilă a adversarului
- Implementat prin restore de snapshot

### Cărți de tip CAT
- Nu au efect special (doar filler)

---

## Protocol de comunicare (overview)

Comunicarea client–server folosește mesaje binare cu:
- header (tip + lungime)
- payload specific mesajului

Mesaje principale:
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

Serverul trimite periodic `MSG_VIEW` către ambii jucători pentru sincronizarea stării.

---

## Limitări

- Doar **2 jucători**
- Reguli simplificate față de jocul original
- Fără combo-uri de pisici
- Un singur meci simultan

---

## Scopul proiectului

Proiect educațional care demonstrează:
- programare în C
- sockets TCP
- separare client/server
- gestionarea stării unui joc multiplayer
- interfață text cu ncurses