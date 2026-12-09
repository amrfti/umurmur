#include "voicetarget.h"
#include "test_util.h"

static int target_count(client_t *client)
{
	struct dlist *itr;
	int count = 0;

	list_iterate(itr, &client->voicetargets)
		count++;
	return count;
}

static void test_add_get_delete(void)
{
	client_t client;
	voicetarget_t *target;
	int i;

	memset(&client, 0, sizeof(client));
	init_list_entry(&client.voicetargets);

	CHECK(Voicetarget_get_id(&client, 5) == NULL);

	Voicetarget_add_id(&client, 5);
	target = Voicetarget_get_id(&client, 5);
	CHECK(target != NULL);
	CHECK(target->id == 5);
	CHECK(target_count(&client) == 1);
	for (i = 0; i < TARGET_MAX_CHANNELS; i++)
		CHECK(target->channels[i].channel == -1);
	for (i = 0; i < TARGET_MAX_SESSIONS; i++)
		CHECK(target->sessions[i] == -1);

	Voicetarget_add_session(&client, 5, 42);
	Voicetarget_add_session(&client, 5, 43);
	target = Voicetarget_get_id(&client, 5);
	CHECK(target->sessions[0] == 42);
	CHECK(target->sessions[1] == 43);
	CHECK(target->sessions[2] == -1);

	Voicetarget_add_channel(&client, 5, 7, true, false);
	target = Voicetarget_get_id(&client, 5);
	CHECK(target->channels[0].channel == 7);
	CHECK(target->channels[0].linked == true);
	CHECK(target->channels[0].children == false);
	CHECK(target->channels[1].channel == -1);

	Voicetarget_add_id(&client, 6);
	CHECK(target_count(&client) == 2);
	CHECK(Voicetarget_get_id(&client, 6) != NULL);
}

static void test_limits(void)
{
	client_t client;
	voicetarget_t *target;
	int i;

	memset(&client, 0, sizeof(client));
	init_list_entry(&client.voicetargets);
	Voicetarget_add_id(&client, 1);

	for (i = 0; i < TARGET_MAX_SESSIONS; i++)
		Voicetarget_add_session(&client, 1, 100 + i);
	Voicetarget_add_session(&client, 1, 999);

	for (i = 0; i < TARGET_MAX_CHANNELS; i++)
		Voicetarget_add_channel(&client, 1, 200 + i, false, true);
	Voicetarget_add_channel(&client, 1, 999, false, true);

	target = Voicetarget_get_id(&client, 1);
	CHECK(target->sessions[0] == 100);
	CHECK(target->sessions[TARGET_MAX_SESSIONS - 1] == 100 + TARGET_MAX_SESSIONS - 1);
	CHECK(target->channels[0].channel == 200);
	CHECK(target->channels[TARGET_MAX_CHANNELS - 1].channel == 200 + TARGET_MAX_CHANNELS - 1);

	/* Adding an unknown target must not create or modify anything. */
	Voicetarget_add_session(&client, 99, 1);
	Voicetarget_add_channel(&client, 99, 1, false, false);
	CHECK(Voicetarget_get_id(&client, 99) == NULL);

	Voicetarget_free_all(&client);
	CHECK(list_empty(&client.voicetargets));
}

static void test_replace_and_free(void)
{
	client_t client;
	voicetarget_t *target;
	int i;

	memset(&client, 0, sizeof(client));
	init_list_entry(&client.voicetargets);

	Voicetarget_add_id(&client, 3);
	Voicetarget_add_session(&client, 3, 77);
	Voicetarget_add_channel(&client, 3, 88, true, true);

	/* Re-adding the same id replaces it with a clean target. */
	Voicetarget_add_id(&client, 3);
	CHECK(target_count(&client) == 1);
	target = Voicetarget_get_id(&client, 3);
	CHECK(target != NULL);
	for (i = 0; i < TARGET_MAX_SESSIONS; i++)
		CHECK(target->sessions[i] == -1);
	for (i = 0; i < TARGET_MAX_CHANNELS; i++)
		CHECK(target->channels[i].channel == -1);

	Voicetarget_del_id(&client, 3);
	CHECK(Voicetarget_get_id(&client, 3) == NULL);
	CHECK(list_empty(&client.voicetargets));

	/* Deleting a missing id is a no-op. */
	Voicetarget_del_id(&client, 3);
	CHECK(list_empty(&client.voicetargets));

	Voicetarget_add_id(&client, 4);
	Voicetarget_add_id(&client, 5);
	Voicetarget_free_all(&client);
	CHECK(list_empty(&client.voicetargets));
}

int main(void)
{
	RUN_TEST(test_add_get_delete);
	RUN_TEST(test_limits);
	RUN_TEST(test_replace_and_free);
	TEST_END();
}
