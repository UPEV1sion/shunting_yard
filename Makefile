CC := gcc
CFLAGS := -Wall -Wextra -Werror -pedantic -ggdb

shunting: src/main.c
	$(CC) $(CFLAGS) -o $@ $^
