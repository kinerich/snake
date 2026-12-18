# snake

Classic snake game for the terminal, written in C with zero dependencies.

## Controls

| Key | Action |
|---|---|
| Arrow keys / WASD | move |
| `p` | pause |
| `q` | quit |

## Build & run

```sh
make
./snake
```

Requires a POSIX terminal (uses `termios` for raw input and ANSI escape
codes for rendering — no ncurses needed).

## How it works

- **Grid**: fixed 30×15 playfield stored as an array of `Point`s forming
  the snake's body (head at index 0)
- **Input**: `termios` puts the tty in raw mode; a `select()`-based poll
  reads keys without blocking, including ANSI arrow-key escape sequences
  (`ESC [ A/B/C/D`)
- **Game loop**: the snake steps every N ticks (~5 moves/sec); food spawns
  at a random free cell; eating grows the snake and adds score
- **Collision**: wall hits and self-collision end the game
- **Rendering**: full-screen redraw each frame using ANSI cursor-home +
  plain characters (`@` head, `o` body, `*` food, `.` empty)

## Possible extensions

- Increasing speed as score grows
- High-score persistence to a file
- Wrap-around (toroidal) mode
- ncurses version for nicer graphics
