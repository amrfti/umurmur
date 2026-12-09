#include "client.h"
#include "test_util.h"

static void test_token_match_and_limit(void)
{
	client_t client;
	char token[32];
	int i;

	memset(&client, 0, sizeof(client));
	init_list_entry(&client.tokens);

	CHECK(!Client_token_match(&client, "anything"));

	Client_token_add(&client, "Alpha");
	CHECK(Client_token_match(&client, "alpha"));
	CHECK(Client_token_match(&client, "ALPHA"));
	CHECK(!Client_token_match(&client, "Alph"));
	CHECK(!Client_token_match(&client, "Beta"));
	CHECK(client.tokencount == 1);

	/* The list is capped at MAX_TOKENS entries. */
	for (i = 0; i < MAX_TOKENS + 10; i++) {
		snprintf(token, sizeof(token), "token-%d", i);
		Client_token_add(&client, token);
	}
	CHECK(client.tokencount == MAX_TOKENS);
	CHECK(Client_token_match(&client, "token-0"));

	Client_token_free(&client);
	CHECK(client.tokencount == 0);
	CHECK(list_empty(&client.tokens));
	CHECK(!Client_token_match(&client, "token-0"));
}

int main(void)
{
	RUN_TEST(test_token_match_and_limit);
	TEST_END();
}
