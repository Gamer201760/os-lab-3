CC     = gcc
CFLAGS = -std=c23 -O2 -Wall -Wextra -pthread

main: main.c
	$(CC) $(CFLAGS) $< -o $@

clean:
	rm -f main

.PHONY: clean
