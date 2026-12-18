/*
 * snake - classic snake game in the terminal (C, no dependencies)
 *
 * Arrow keys / WASD to move, 'q' to quit, 'p' to pause.
 * ANSI escape codes for rendering, termios for raw input.
 *
 * Build: make
 * Run:   ./snake
 */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <termios.h>
#include <ctype.h>
#include <time.h>
#include <sys/select.h>

#define W 30
#define H 15
#define MAXLEN (W * H)

typedef struct { int x, y; } Point;

static Point snake[MAXLEN];
static int len = 3;
static Point dir = {1, 0};
static Point food;
static int score = 0, alive = 1, paused = 0;
static struct termios orig;

static void die(const char *msg) { perror(msg); exit(1); }

static int raw_enabled = 0;

static void enter_raw(void) {
    if (tcgetattr(STDIN_FILENO, &orig) != 0) {
        fprintf(stderr, "warning: stdin is not a tty, input may echo\n");
        return;
    }
    struct termios raw = orig;
    raw.c_lflag &= ~(ICANON | ECHO);
    raw.c_cc[VMIN] = 0;
    raw.c_cc[VTIME] = 0;
    if (tcsetattr(STDIN_FILENO, TCSANOW, &raw) != 0) die("tcsetattr");
    raw_enabled = 1;
}

static void leave_raw(void) {
    if (raw_enabled) tcsetattr(STDIN_FILENO, TCSANOW, &orig);
    printf("\033[?25h\033[0m\n");
}

static void draw(void) {
    printf("\033[H");  /* home */
    for (int y = 0; y < H; y++) {
        for (int x = 0; x < W; x++) {
            int is_head = (x == snake[0].x && y == snake[0].y);
            int is_body = 0;
            for (int i = 1; i < len; i++)
                if (snake[i].x == x && snake[i].y == y) { is_body = 1; break; }
            if (is_head)      putchar('@');
            else if (is_body) putchar('o');
            else if (x == food.x && y == food.y) putchar('*');
            else              putchar('.');
        }
        putchar('\n');
    }
    printf("score: %d   length: %d   (arrows/WASD move, p pause, q quit)\n",
           score, len);
    fflush(stdout);
}

static int on_snake(Point p, int upto) {
    for (int i = 0; i < upto; i++)
        if (snake[i].x == p.x && snake[i].y == p.y) return 1;
    return 0;
}

static void spawn_food(void) {
    Point p;
    do {
        p.x = rand() % W;
        p.y = rand() % H;
    } while (on_snake(p, len));
    food = p;
}

static void step(void) {
    Point head = {snake[0].x + dir.x, snake[0].y + dir.y};
    if (head.x < 0 || head.x >= W || head.y < 0 || head.y >= H ||
        on_snake(head, len - 1)) {
        alive = 0;
        return;
    }
    memmove(&snake[1], &snake[0], sizeof(Point) * (len - 1));
    snake[0] = head;
    if (head.x == food.x && head.y == food.y) {
        if (len < MAXLEN) len++;
        score += 10;
        spawn_food();
    }
}

static int read_key(void) {
    struct timeval tv = {0, 80000};  /* 80ms poll */
    fd_set fds;
    FD_ZERO(&fds);
    FD_SET(STDIN_FILENO, &fds);
    if (select(STDIN_FILENO + 1, &fds, NULL, NULL, &tv) <= 0)
        return 0;
    char c;
    if (read(STDIN_FILENO, &c, 1) != 1) return 0;
    if (c == '\033') {  /* escape sequence: arrow keys */
        char seq[2];
        struct timeval t2 = {0, 50000};
        fd_set f2; FD_ZERO(&f2); FD_SET(STDIN_FILENO, &f2);
        if (select(STDIN_FILENO + 1, NULL, NULL, &f2, &t2) > 0 &&
            read(STDIN_FILENO, seq, 1) == 1 && seq[0] == '[') {
            if (select(STDIN_FILENO + 1, NULL, NULL, &f2, &t2) > 0 &&
                read(STDIN_FILENO, seq + 1, 1) == 1)
                c = seq[1];
        }
    }
    return (unsigned char)c;
}

int main(void) {
    srand((unsigned)time(NULL));
    printf("\033[2J\033[?25l");  /* clear, hide cursor */
    enter_raw();
    atexit(leave_raw);

    snake[0] = (Point){W / 2, H / 2};
    snake[1] = (Point){W / 2 - 1, H / 2};
    snake[2] = (Point){W / 2 - 2, H / 2};
    spawn_food();

    int tick = 0;
    while (alive) {
        draw();
        if (paused) { usleep(100000); continue; }

        int k = read_key();
        switch (k) {
        case 'q': case 'Q': alive = 0; break;
        case 'p': case 'P': paused = !paused; break;
        /* WASD (lowercase) and arrow keys (A=up B=down C=right D=left) */
        case 'w': case 'W': case 'A':
            if (dir.y != 1) { dir = (Point){0, -1}; }
            break;
        case 's': case 'S': case 'B':
            if (dir.y != -1) { dir = (Point){0, 1}; }
            break;
        case 'a': case 'D':
            if (dir.x != 1) { dir = (Point){-1, 0}; }
            break;
        case 'd': case 'C':
            if (dir.x != -1) { dir = (Point){1, 0}; }
            break;
        }

        if (++tick % 4 == 0) step();  /* ~5 updates/sec */
        usleep(20000);
    }
    draw();
    printf("\n*** game over — score %d ***\n", score);
    return 0;
}
