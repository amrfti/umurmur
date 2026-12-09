#ifndef UMURMUR_TEST_UTIL_H
#define UMURMUR_TEST_UTIL_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int test_checks;
static int test_failures;

#define CHECK(_cond_) do { \
	test_checks++; \
	if (!(_cond_)) { \
		test_failures++; \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #_cond_); \
	} \
} while (0)

#define CHECK_STR(_actual_, _expected_) do { \
	const char *_a = (_actual_); \
	const char *_e = (_expected_); \
	test_checks++; \
	if (_a == NULL || _e == NULL ? _a != _e : strcmp(_a, _e) != 0) { \
		test_failures++; \
		fprintf(stderr, "%s:%d: CHECK_STR failed: got \"%s\", expected \"%s\"\n", \
		        __FILE__, __LINE__, _a ? _a : "(null)", _e ? _e : "(null)"); \
	} \
} while (0)

#define RUN_TEST(_test_, ...) do { \
	int _before = test_failures; \
	_test_(__VA_ARGS__); \
	printf("%s: %s\n", #_test_, test_failures == _before ? "ok" : "FAIL"); \
} while (0)

#define TEST_END() do { \
	printf("%d checks, %d failure(s)\n", test_checks, test_failures); \
	return test_failures ? EXIT_FAILURE : EXIT_SUCCESS; \
} while (0)

#endif // UMURMUR_TEST_UTIL_H
