#include "pds.h"
#include "test_util.h"

static void check_numval_roundtrip(uint64_t value)
{
	uint8_t buf[32];
	pds_t *enc = Pds_create(buf, sizeof(buf));
	pds_t *dec;
	uint64_t decoded;

	Pds_add_numval(enc, value);
	CHECK(enc->bOk);
	CHECK(enc->offset > 0 || value == 0);
	CHECK(enc->offset <= 9);

	dec = Pds_create(buf, (int)enc->offset);
	decoded = Pds_get_numval(dec);
	CHECK(dec->bOk);
	CHECK(decoded == value);
	CHECK(dec->offset == enc->offset);

	Pds_free(dec);
	Pds_free(enc);
}

static void test_numval_roundtrip(void)
{
	static const uint64_t values[] = {
		0, 1, 0x7f, 0x80, 0x3fff, 0x4000, 0x1fffff, 0x200000,
		0xfffffff, 0x10000000, 0xffffffffULL, 0x100000000ULL,
		0x123456789abcdef0ULL, 0x8000000000000000ULL
	};
	static const uint64_t signed_values[] = {
		(uint64_t)-1, (uint64_t)-2, (uint64_t)-4, (uint64_t)-5,
		(uint64_t)-1000, (uint64_t)INT32_MIN
	};
	size_t i;

	for (i = 0; i < sizeof(values) / sizeof(values[0]); i++)
		check_numval_roundtrip(values[i]);
	for (i = 0; i < sizeof(signed_values) / sizeof(signed_values[0]); i++)
		check_numval_roundtrip(signed_values[i]);
}

static void test_append_bounds(void)
{
	uint8_t buf[4] = {0};
	pds_t *pds = Pds_create(buf, sizeof(buf));

	Pds_append_data_nosize(pds, (const uint8_t *)"AB", 2);
	CHECK(pds->bOk);
	CHECK(pds->offset == 2);
	CHECK(pds->overshoot == 0);

	/* The second append does not fit. The remaining buffer must be zeroed
	 * and the overshoot recorded instead of writing out of bounds. */
	Pds_append_data_nosize(pds, (const uint8_t *)"CDEF", 4);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 4);
	CHECK(pds->overshoot == 2);
	CHECK(memcmp(buf, "AB\0\0", 4) == 0);

	Pds_free(pds);
}

static void test_next8_bounds(void)
{
	uint8_t buf[2] = {0x11, 0x22};
	pds_t *pds = Pds_create(buf, sizeof(buf));

	CHECK(Pds_next8(pds) == 0x11);
	CHECK(Pds_next8(pds) == 0x22);
	CHECK(pds->bOk);
	CHECK(Pds_next8(pds) == 0);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 2);

	Pds_free(pds);
}

static void test_skip_bounds(void)
{
	uint8_t buf[4] = {0};
	pds_t *pds = Pds_create(buf, sizeof(buf));

	CHECK(Pds_skip(pds, 2) == 2);
	CHECK(pds->offset == 2);
	CHECK(pds->bOk);

	CHECK(Pds_skip(pds, 3) == 0);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 2);
	Pds_free(pds);

	pds = Pds_create(buf, sizeof(buf));
	CHECK(Pds_skip(pds, -1) == 0);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 0);
	Pds_free(pds);
}

static void test_truncated_numval(void)
{
	uint8_t buf[2] = {0xF4, 0x01};
	pds_t *pds = Pds_create(buf, sizeof(buf));

	/* A 64-bit marker without its payload must not read past the buffer. */
	(void)Pds_get_numval(pds);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 2);
	Pds_free(pds);

	pds = Pds_create(NULL, 0);
	(void)Pds_get_numval(pds);
	CHECK(!pds->bOk);
	Pds_free(pds);
}

static void test_append_overflow(void)
{
	uint8_t buf[1] = {0};
	pds_t *pds = Pds_create(buf, 0);

	Pds_add_numval(pds, 1);
	CHECK(!pds->bOk);
	CHECK(pds->offset == 0);
	CHECK(pds->overshoot == 1);
	Pds_free(pds);
}

int main(void)
{
	RUN_TEST(test_numval_roundtrip);
	RUN_TEST(test_append_bounds);
	RUN_TEST(test_next8_bounds);
	RUN_TEST(test_skip_bounds);
	RUN_TEST(test_truncated_numval);
	RUN_TEST(test_append_overflow);
	TEST_END();
}
