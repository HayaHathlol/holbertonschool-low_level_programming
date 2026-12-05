#include "main.h"

/**
 * check_prime - checks if n has a divisor starting from i
 * @n: the number
 * @i: the divisor to test
 *
 * Return: 1 if n is prime, otherwise 0
 */
int check_prime(int n, int i)
{
	if (i > n / i)
		return (1);
	if (n % i == 0)
		return (0);
	return (check_prime(n, i + 1));
}

/**
 * is_prime_number - checks if a number is prime
 * @n: the number
 *
 * Return: 1 if n is prime, otherwise 0
 */
int is_prime_number(int n)
{
	if (n < 2)
		return (0);
	return (check_prime(n, 2));
}
