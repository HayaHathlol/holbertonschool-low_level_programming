.RECIPEPREFIX = >
CC = gcc
CFLAGS = -Wall -Werror -Wextra -pedantic -std=gnu89 -g

all: recursion heap

recursion: recursion.c
> $(CC) $(CFLAGS) recursion.c -o recursion

heap: heap.c
> $(CC) $(CFLAGS) heap.c -o heap

clean:
> rm -f recursion heap
