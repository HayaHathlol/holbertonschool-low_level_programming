.RECIPEPREFIX = >
CC = gcc
CFLAGS = -Wall -Werror -Wextra -pedantic -std=gnu89 -g
BUGGYFLAGS = -Wall -Wextra -pedantic -std=gnu89 -g

all: recursion heap buggy crash

recursion: recursion.c
> $(CC) $(CFLAGS) recursion.c -o recursion

heap: heap.c
> $(CC) $(CFLAGS) heap.c -o heap

buggy: buggy.c
> $(CC) $(BUGGYFLAGS) buggy.c -o buggy

crash: crash.c
> $(CC) $(CFLAGS) crash.c -o crash

clean:
> rm -f recursion heap buggy crash
