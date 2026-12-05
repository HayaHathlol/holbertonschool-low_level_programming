#include "main.h"

/**
 * find_sqrt - finds the natural square root of n, starting from i
 * @n: the number
 * @i: the number to test
 *
 * Return: the natural square root, or -1 if there is none
 */
int find_sqrt(int n, int i)
{
	if (i > n / i)
		return (-1);
	if (i * i == n)
		return (i);
	return (find_sqrt(n, i + 1));
}

/**
 * _sqrt_recursion - returns the natural square root of a number
 * @n: the number
 *
 * Return: the natural square root, or -1 if there is none
 */
int _sqrt_recursion(int n)
{
	if (n < 0)
		return (-1);
	if (n == 0 || n == 1)
		return (n);
	return (find_sqrt(n, 1));
}
