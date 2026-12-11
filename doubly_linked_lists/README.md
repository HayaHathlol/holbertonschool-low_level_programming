# 0x17. C - Doubly linked lists

## Description
This project covers doubly linked lists in C: how to use them, and how to
add, delete, and search nodes.

## Data structure
```c
typedef struct dlistint_s
{
	int n;
	struct dlistint_s *prev;
	struct dlistint_s *next;
} dlistint_t;
```

## Files
| File | Description |
|------|-------------|
| `lists.h` | Header file with the struct and the prototypes |
| `0-print_dlistint.c` | Prints all the elements of a `dlistint_t` list and returns the number of nodes |

## Compilation
```bash
gcc -Wall -pedantic -Werror -Wextra -std=gnu89 0-main.c 0-print_dlistint.c -o a
```
