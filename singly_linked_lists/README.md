cat > README.md << 'EOF'
# Singly Linked Lists

This directory contains C functions that work with singly linked lists, written for the Holberton School low-level programming curriculum.

## Data structure

~~~c
typedef struct list_s
{
	char *str;
	unsigned int len;
	struct list_s *next;
} list_t;
~~~

## Files

| File | Description |
|------|-------------|
| `lists.h` | Header file with the `list_t` structure and all function prototypes |
| `0-print_list.c` | Prints all the elements of a `list_t` list and returns the number of nodes |

## Compilation

~~~
gcc -Wall -pedantic -Werror -Wextra -std=gnu89 0-main.c 0-print_list.c -o a
~~~
EOF
git add README.md
git commit -m "Add README"
git push
