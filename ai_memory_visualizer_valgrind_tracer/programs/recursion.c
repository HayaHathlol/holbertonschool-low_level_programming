#include <stdio.h>

/**
 * factorial - computes n! recursively
 * @n: the number
 *
 * Return: n!
 */
int factorial(int n)
{
	int result;

	if (n <= 1)
		return (1);
	result = n * factorial(n - 1);
	return (result);
}

/**
 * main - entry point
 *
 * Return: 0
 */
int main(void)
{
	int x = 3;
	int f;

	f = factorial(x);
	printf("%d! = %d\n", x, f);
	return (0);
}
