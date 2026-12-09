#include "timer.h"
#include "test_util.h"

static void test_init_and_elapsed(void)
{
	etimer_t timer;

	Timer_init(&timer);
	/* Should be much less than a second old. */
	CHECK(Timer_elapsed(&timer) < 1000000ULL);
	CHECK(!Timer_isElapsed(&timer, UINT64_MAX));
}

static void test_restart(void)
{
	etimer_t timer;
	uint64_t elapsed;

	Timer_init(&timer);
	elapsed = Timer_restart(&timer);
	CHECK(elapsed < 1000000ULL);
	CHECK(Timer_elapsed(&timer) < 1000000ULL);
}

static void test_epoch_timer(void)
{
	etimer_t timer = 0;

	/* A timer started at the monotonic epoch has definitely elapsed. */
	CHECK(Timer_elapsed(&timer) > 0);
	CHECK(Timer_isElapsed(&timer, 1));
}

int main(void)
{
	RUN_TEST(test_init_and_elapsed);
	RUN_TEST(test_restart);
	RUN_TEST(test_epoch_timer);
	TEST_END();
}
