#include "messages.h"
#include "client.h"
#include "test_util.h"

static void test_ping_roundtrip(void)
{
	uint8_t wire[BUFSIZE];
	message_t *message;
	message_t *decoded;
	uint32_t wire_length;
	int length;

	message = Msg_create(Ping);
	CHECK(message != NULL);
	message->payload.ping->has_timestamp = true;
	message->payload.ping->timestamp = 0x0123456789abcdefULL;
	message->payload.ping->has_udp_packets = true;
	message->payload.ping->udp_packets = 42;

	length = Msg_messageToNetwork(message, wire);
	CHECK(length > 6);
	CHECK(wire[0] == 0);
	CHECK(wire[1] == Ping);
	wire_length = ((uint32_t)wire[2] << 24) | ((uint32_t)wire[3] << 16) |
	              ((uint32_t)wire[4] << 8) | wire[5];
	CHECK(wire_length == (uint32_t)(length - 6));

	decoded = Msg_networkToMessage(wire, length);
	CHECK(decoded != NULL);
	if (decoded != NULL) {
		CHECK(decoded->messageType == Ping);
		CHECK(decoded->payload.ping->has_timestamp);
		CHECK(decoded->payload.ping->timestamp == 0x0123456789abcdefULL);
		CHECK(decoded->payload.ping->has_udp_packets);
		CHECK(decoded->payload.ping->udp_packets == 42);
		Msg_free(decoded);
	}

	Msg_free(message);
}

static void test_voice_roundtrip(void)
{
	uint8_t voice[] = { 0x40, 'v', 'o', 'i', 'c', 'e' };
	uint8_t wire[BUFSIZE];
	message_t *message;
	message_t *decoded;
	int length;

	message = Msg_CreateVoiceMsg(voice, sizeof(voice));
	length = Msg_messageToNetwork(message, wire);
	CHECK(length == (int)sizeof(voice) + 6);

	decoded = Msg_networkToMessage(wire, length);
	CHECK(decoded != NULL);
	if (decoded != NULL) {
		CHECK(decoded->messageType == UDPTunnel);
		CHECK(decoded->payload.UDPTunnel->packet.len == sizeof(voice));
		CHECK(memcmp(decoded->payload.UDPTunnel->packet.data, voice,
		             sizeof(voice)) == 0);
		Msg_free(decoded);
	}

	Msg_free(message);
}

static void test_ban_list(void)
{
	uint8_t address[16] = {
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0xff, 0xff, 192, 0, 2, 1
	};
	message_t *message = Msg_banList_create(1);
	uint8_t *got_address;
	char *name, *hash, *reason, *start;
	uint32_t mask, duration;

	CHECK(message != NULL);
	Msg_banList_addEntry(message, 0, address, 24, "name", "hash",
	                     "reason", "2020-01-01T00:00:00Z", 60);

	Msg_banList_getEntry(message, 0, &got_address, &mask, &name, &hash,
	                     &reason, &start, &duration);
	CHECK(memcmp(got_address, address, 16) == 0);
	CHECK(mask == 24);
	CHECK_STR(name, "name");
	CHECK_STR(hash, "hash");
	CHECK_STR(reason, "reason");
	CHECK_STR(start, "2020-01-01T00:00:00Z");
	CHECK(duration == 60);

	Msg_free(message);
}

static void test_refcount(void)
{
	message_t *message = Msg_create(Ping);

	CHECK(message->refcount == 1);
	Msg_inc_ref(message);
	CHECK(message->refcount == 2);
	Msg_free(message);
	CHECK(message->refcount == 1);
	Msg_free(message);
}

static void test_invalid_input(void)
{
	/* Unknown message type. */
	uint8_t unknown[6] = { 0x03, 0xe7, 0x00, 0x00, 0x00, 0x00 };
	CHECK(Msg_networkToMessage(unknown, sizeof(unknown)) == NULL);

	/* Malformed protobuf payload: field number zero is invalid. */
	{
		uint8_t malformed[7] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x00 };
		CHECK(Msg_networkToMessage(malformed, sizeof(malformed)) == NULL);
	}

	/* Buffers that are too short to even contain a preamble. */
	CHECK(Msg_networkToMessage(NULL, 0) == NULL);
	CHECK(Msg_networkToMessage(unknown, 0) == NULL);
	CHECK(Msg_networkToMessage(unknown, 3) == NULL);
	CHECK(Msg_networkToMessage(unknown, 5) == NULL);

	/* The length in the preamble must fit in the supplied buffer. */
	{
		uint8_t oversized[6] = { 0x00, Ping, 0x00, 0x00, 0x10, 0x00 };
		CHECK(Msg_networkToMessage(oversized, sizeof(oversized)) == NULL);
	}

	/* A zero-length voice message is legal but must not allocate a payload
	 * that is larger than the data we actually received. */
	{
		uint8_t empty_voice[6] = { 0x00, UDPTunnel, 0x00, 0x00, 0x00, 0x00 };
		message_t *message = Msg_networkToMessage(empty_voice, sizeof(empty_voice));
		CHECK(message != NULL);
		if (message != NULL) {
			CHECK(message->payload.UDPTunnel->packet.len == 0);
			Msg_free(message);
		}
	}
}

int main(void)
{
	RUN_TEST(test_ping_roundtrip);
	RUN_TEST(test_voice_roundtrip);
	RUN_TEST(test_ban_list);
	RUN_TEST(test_refcount);
	RUN_TEST(test_invalid_input);
	TEST_END();
}
