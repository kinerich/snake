CC      ?= cc
CFLAGS  ?= -O2 -Wall -Wextra -std=c11
TARGET   = snake
SRC      = src/snake.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f $(TARGET)

.PHONY: all clean
