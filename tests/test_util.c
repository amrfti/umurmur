#include "util.h"
#include "test_util.h"

static void fill_ipv4(struct sockaddr_storage *address, const char *text,
                      unsigned short port)
{
	struct sockaddr_in *in = (struct sockaddr_in *)address;

	memset(address, 0, sizeof(*address));
	in->sin_family = AF_INET;
	in->sin_port = htons(port);
	CHECK(inet_pton(AF_INET, text, &in->sin_addr) == 1);
}

static void fill_ipv6(struct sockaddr_storage *address, const char *text,
                      unsigned short port)
{
	struct sockaddr_in6 *in6 = (struct sockaddr_in6 *)address;

	memset(address, 0, sizeof(*address));
	in6->sin6_family = AF_INET6;
	in6->sin6_port = htons(port);
	CHECK(inet_pton(AF_INET6, text, &in6->sin6_addr) == 1);
}

static void test_ipv4(void)
{
	struct sockaddr_storage address;
	char *text;

	fill_ipv4(&address, "192.0.2.42", 64738);
	text = Util_addressToString(&address);
	CHECK_STR(text, "192.0.2.42");
	free(text);
	CHECK(Util_addressToPort(&address) == 64738);
}

static void test_ipv6(void)
{
	struct sockaddr_storage address;
	char *text;

	fill_ipv6(&address, "2001:db8::1", 1234);
	text = Util_addressToString(&address);
	CHECK_STR(text, "2001:db8::1");
	free(text);
	CHECK(Util_addressToPort(&address) == 1234);
}

static void test_unsupported_family(void)
{
	struct sockaddr_storage address;

	memset(&address, 0, sizeof(address));
	address.ss_family = AF_UNIX;
	CHECK(Util_addressToString(&address) == NULL);
	CHECK(Util_addressToPort(&address) == 0);
}

static void test_client_helpers(void)
{
	client_t client;
	char *text;

	memset(&client, 0, sizeof(client));
	fill_ipv4(&client.remote_tcp, "198.51.100.7", 1000);
	fill_ipv6(&client.remote_udp, "2001:db8::2", 2000);

	text = Util_clientAddressToString(&client);
	CHECK_STR(text, "198.51.100.7");
	free(text);
	CHECK(Util_clientAddressToPortTCP(&client) == 1000);
	CHECK(Util_clientAddressToPortUDP(&client) == 2000);
}

int main(void)
{
	RUN_TEST(test_ipv4);
	RUN_TEST(test_ipv6);
	RUN_TEST(test_unsupported_family);
	RUN_TEST(test_client_helpers);
	TEST_END();
}
