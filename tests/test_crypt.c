#include "crypt.h"
#include "test_util.h"

#if defined(USE_MBEDTLS4)
#include <psa/crypto.h>
#endif

static void crypt_setup(cryptState_t *cs)
{
	int i;

	CryptState_init(cs);

#if defined(USE_MBEDTLS4)
	CHECK(psa_crypto_init() == PSA_SUCCESS);
#endif

	for (i = 0; i < AES_BLOCK_SIZE; i++)
		cs->raw_key[i] = (uint8_t)(0x40 + i);

	CRYPT_SET_ENC_KEY(&cs->encrypt_key, cs->raw_key, 128);
	CRYPT_SET_DEC_KEY(&cs->decrypt_key, cs->raw_key, 128);

	memset(cs->encrypt_iv, 0, AES_BLOCK_SIZE);
	memset(cs->decrypt_iv, 0, AES_BLOCK_SIZE);
	cs->bInit = true;
}

static void test_valid_state(void)
{
	cryptState_t cs;

	CryptState_init(&cs);
	CHECK(!CryptState_isValid(&cs));
	crypt_setup(&cs);
	CHECK(CryptState_isValid(&cs));
	CryptState_cleanup(&cs);
	CHECK(!CryptState_isValid(&cs));
}

static void test_roundtrip(void)
{
	static const unsigned int lengths[] = { 0, 1, 15, 16, 17, 31, 32, 64, 128 };
	unsigned char plain[128], encrypted[128 + 4], decrypted[128];
	size_t i;

	for (i = 0; i < sizeof(plain); i++)
		plain[i] = (unsigned char)(i * 31 + 7);

	for (i = 0; i < sizeof(lengths) / sizeof(lengths[0]); i++) {
		unsigned int len = lengths[i];
		cryptState_t cs;

		crypt_setup(&cs);
		CryptState_encrypt(&cs, plain, encrypted, len);
		CHECK(CryptState_decrypt(&cs, encrypted, decrypted, len + 4));
		CHECK(memcmp(plain, decrypted, len) == 0);
		CHECK(cs.uiGood == 1);
		CHECK(cs.uiLate == 0);
		CHECK(cs.uiLost == 0);
		CryptState_cleanup(&cs);
	}
}

static void test_sequential_packets(void)
{
	unsigned char plain1[16], plain2[16];
	unsigned char encrypted1[20], encrypted2[20];
	unsigned char decrypted1[16], decrypted2[16];
	cryptState_t cs;
	int i;

	for (i = 0; i < 16; i++) {
		plain1[i] = (unsigned char)i;
		plain2[i] = (unsigned char)(0xff - i);
	}

	crypt_setup(&cs);
	CryptState_encrypt(&cs, plain1, encrypted1, sizeof(plain1));
	CryptState_encrypt(&cs, plain2, encrypted2, sizeof(plain2));

	CHECK(CryptState_decrypt(&cs, encrypted1, decrypted1, sizeof(encrypted1)));
	CHECK(CryptState_decrypt(&cs, encrypted2, decrypted2, sizeof(encrypted2)));
	CHECK(memcmp(plain1, decrypted1, sizeof(plain1)) == 0);
	CHECK(memcmp(plain2, decrypted2, sizeof(plain2)) == 0);
	CHECK(cs.uiGood == 2);
	CryptState_cleanup(&cs);
}

static void test_rejects_short_input(void)
{
	cryptState_t cs;
	unsigned char source[8] = {0};
	unsigned char dest[8];
	unsigned char iv[AES_BLOCK_SIZE];

	crypt_setup(&cs);
	memcpy(iv, cs.decrypt_iv, AES_BLOCK_SIZE);

	CHECK(!CryptState_decrypt(&cs, source, dest, 0));
	CHECK(!CryptState_decrypt(&cs, source, dest, 3));
	CHECK(memcmp(iv, cs.decrypt_iv, AES_BLOCK_SIZE) == 0);
	CHECK(cs.uiGood == 0);
	CryptState_cleanup(&cs);
}

static void test_rejects_tampering(void)
{
	cryptState_t cs;
	unsigned char plain[16], encrypted[20], decrypted[16];
	unsigned char iv[AES_BLOCK_SIZE];
	int i;

	for (i = 0; i < 16; i++)
		plain[i] = (unsigned char)(0x80 + i);

	crypt_setup(&cs);
	CryptState_encrypt(&cs, plain, encrypted, sizeof(plain));
	memcpy(iv, cs.decrypt_iv, AES_BLOCK_SIZE);

	/* Corrupt the tag. Decryption must fail and restore the IV so the next
	 * genuine packet is not desynchronised. */
	encrypted[1] ^= 0x80;
	CHECK(!CryptState_decrypt(&cs, encrypted, decrypted, sizeof(encrypted)));
	CHECK(memcmp(iv, cs.decrypt_iv, AES_BLOCK_SIZE) == 0);
	CHECK(cs.uiGood == 0);
	encrypted[1] ^= 0x80;

	/* Corrupt the ciphertext. This also invalidates the tag. */
	encrypted[4] ^= 0x01;
	CHECK(!CryptState_decrypt(&cs, encrypted, decrypted, sizeof(encrypted)));
	CHECK(memcmp(iv, cs.decrypt_iv, AES_BLOCK_SIZE) == 0);
	CHECK(cs.uiGood == 0);

	CryptState_cleanup(&cs);
}

int main(void)
{
	RUN_TEST(test_valid_state);
	RUN_TEST(test_roundtrip);
	RUN_TEST(test_sequential_packets);
	RUN_TEST(test_rejects_short_input);
	RUN_TEST(test_rejects_tampering);
	TEST_END();
}
