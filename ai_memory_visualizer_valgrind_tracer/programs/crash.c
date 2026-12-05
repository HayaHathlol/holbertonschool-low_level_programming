#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * create_buffer - allocates a buffer of size bytes for the caller
 * @buf: pointer that should receive the new buffer
 * @size: number of bytes to allocate
 */
void create_buffer(char *buf, int size)
{
	buf = malloc(size);
	if (buf == NULL)
		return;
	buf[0] = '\0';
}

/**
 * main - entry point, crashes with a segmentation fault
 *
 * Return: 0
 */
int main(void)
{
	char *message = NULL;

	create_buffer(message, 32);
	strcpy(message, "Hello, Holberton");
	printf("%s\n", message);
	free(message);
	return (0);
}
