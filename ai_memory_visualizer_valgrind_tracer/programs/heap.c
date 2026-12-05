#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * make_copy - duplicates a string on the heap
 * @src: the string to copy
 *
 * Return: pointer to the new copy, or NULL on failure
 */
char *make_copy(const char *src)
{
	char *dst;

	dst = malloc(strlen(src) + 1);
	if (dst == NULL)
		return (NULL);
	strcpy(dst, src);
	return (dst);
}

/**
 * main - entry point
 *
 * Return: 0 on success, 1 on failure
 */
int main(void)
{
	char *a;
	char *b;
	int *arr;

	a = make_copy("Holberton");
	if (a == NULL)
		return (1);
	b = a;
	b[0] = 'h';
	printf("%s %s\n", a, b);
	free(a);
	a = NULL;

	arr = malloc(sizeof(int) * 3);
	if (arr == NULL)
		return (1);
	arr[0] = 10;
	arr[1] = 20;
	arr[2] = 30;
	printf("%d %d %d\n", arr[0], arr[1], arr[2]);
	free(arr);
	return (0);
}
