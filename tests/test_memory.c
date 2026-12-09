#include "memory.h"
#include "test_util.h"

#include <stdint.h>
#include <sys/wait.h>
#include <unistd.h>

static void test_normal_allocation(void)
{
	unsigned char *memory;

	memory = Memory_safeMalloc(4, 8);
	CHECK(memory != NULL);
	memset(memory, 0xa5, 4 * 8);
	free(memory);

	memory = Memory_safeCalloc(4, 8);
	CHECK(memory != NULL);
	CHECK(memory[0] == 0);
	CHECK(memory[31] == 0);
	free(memory);
}

static void test_overflow_is_fatal(void)
{
	pid_t child;
	int status;

	child = fork();
	CHECK(child >= 0);
	if (child == 0) {
		/* Log_fatal() writes to stderr; keep the test output clean. */
		if (freopen("/dev/null", "w", stderr) == NULL)
			_exit(2);
		(void)Memory_safeMalloc(SIZE_MAX, 2);
		_exit(0);
	}

	CHECK(waitpid(child, &status, 0) == child);
	CHECK(WIFEXITED(status));
	CHECK(WEXITSTATUS(status) == 1);
}

int main(void)
{
	RUN_TEST(test_normal_allocation);
	RUN_TEST(test_overflow_is_fatal);
	TEST_END();
}
