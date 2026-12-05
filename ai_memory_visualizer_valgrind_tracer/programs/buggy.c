#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/**
 * make_buffer - allocates a buffer of n ints, filled with 0..n-1
 * @n: number of ints
 *
 * Return: pointer to the buffer
 */
int *make_buffer(int n)
{
	int *buf;
	int i;

	buf = malloc(sizeof(int) * n);
	if (buf == NULL)
		return (NULL);
	for (i = 0; i < n; i++)
		buf[i] = i;
	return (buf);
}

/**
 * main - entry point, contains intentional memory bugs
 *
 * Return: 0
 */
int main(void)
{
	int *nums;
	int *scores;
	char *name;
	int sum;

	nums = make_buffer(3);
	printf("nums[3] = %d\n", nums[3]);
	free(nums);

	name = malloc(6);
	strcpy(name, "Haya");
	free(name);
	printf("name[0] = %c\n", name[0]);

	scores = malloc(sizeof(int) * 2);
	scores[0] = 50;
	sum = scores[0] + scores[1];
	if (sum > 60)
		printf("sum > 60\n");
	else
		printf("sum <= 60\n");

	scores = make_buffer(4);
	printf("scores[1] = %d\n", scores[1]);
	free(scores);
	return (0);
}
