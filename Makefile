CC := gcc
CFLAGS := -Wall -Wextra -Werror -pedantic -ggdb

shunting: main.c
	$(CC) $(CFLAGS) -o $@ $^
