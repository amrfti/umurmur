#include "ban.h"
#include "conf.h"
#include "messages.h"
#include "test_util.h"

#include <sys/socket.h>
#include <unistd.h>

static char *make_temp_path(void)
{
	char path[] = "/tmp/umurmur-test-XXXXXX";
	int fd = mkstemp(path);

	if (fd < 0) {
		perror("mkstemp");
		exit(EXIT_FAILURE);
	}
	close(fd);
	return strdup(path);
}

static void write_text(const char *path, const char *text)
{
	FILE *file = fopen(path, "w");

	if (file == NULL) {
		perror("fopen");
		exit(EXIT_FAILURE);
	}
	if (fputs(text, file) == EOF) {
		perror("fputs");
		fclose(file);
		exit(EXIT_FAILURE);
	}
	fclose(file);
}

static void fill_ipv4(struct sockaddr_storage *address, const char *text)
{
	struct sockaddr_in *in = (struct sockaddr_in *)address;

	memset(address, 0, sizeof(*address));
	in->sin_family = AF_INET;
	in->sin_port = htons(64738);
	CHECK(inet_pton(AF_INET, text, &in->sin_addr) == 1);
}

static void fill_ipv6(struct sockaddr_storage *address, const char *text)
{
	struct sockaddr_in6 *in6 = (struct sockaddr_in6 *)address;

	memset(address, 0, sizeof(*address));
	in6->sin6_family = AF_INET6;
	in6->sin6_port = htons(64738);
	CHECK(inet_pton(AF_INET6, text, &in6->sin6_addr) == 1);
}

static void test_ipv6_subnet_ban(void)
{
	static char hash[] = "0102030405060708090a0b0c0d0e0f1011121314";
	uint8_t address[16];
	struct sockaddr_storage inside, outside, exact;
	message_t *list;

	CHECK(inet_pton(AF_INET6, "2001:db8::1", address) == 1);
	list = Msg_banList_create(1);
	CHECK(list != NULL);
	Msg_banList_addEntry(list, 0, address, 64, "subnet", hash, "test",
	                     "1970-01-01T00:00:00", 0);
	Ban_putBanList(list, 1);
	Msg_free(list);

	fill_ipv6(&inside, "2001:db8::abcd");
	fill_ipv6(&exact, "2001:db8::1");
	fill_ipv6(&outside, "2001:db9::1");
	CHECK(Ban_isBannedAddr(&inside));
	CHECK(Ban_isBannedAddr(&exact));
	CHECK(!Ban_isBannedAddr(&outside));

	/* The subnet survives the message round trip. */
	list = Ban_getBanList();
	CHECK(list != NULL);
	if (list != NULL) {
		uint8_t *got_address;
		uint32_t mask, duration;
		char *name, *got_hash, *reason, *start;

		CHECK(list->payload.banList->n_bans == 1);
		Msg_banList_getEntry(list, 0, &got_address, &mask, &name, &got_hash,
		                     &reason, &start, &duration);
		CHECK(mask == 64);
		CHECK(memcmp(got_address, address, 16) == 0);
		CHECK_STR(got_hash, hash);
		Msg_free(list);
	}

	Ban_clearBanList();
}

static void test_config_defaults(void)
{
	char *empty = make_temp_path();

	CHECK(Conf_ok(empty));
	CHECK(!Conf_ok("/nonexistent/umurmur-test.conf"));

	Conf_init(empty);
	CHECK(getIntConf(MAX_CLIENTS) == 10);
	CHECK(getIntConf(MAX_BANDWIDTH) == 48000);
	CHECK(getIntConf(BINDPORT) == 64738);
	CHECK(getIntConf(BINDPORT6) == 64738);
	CHECK(getIntConf(BAN_LENGTH) == 3600);
	CHECK_STR(getStrConf(WELCOMETEXT), "Welcome to uMurmur!");
	CHECK_STR(getStrConf(PASSPHRASE), "");
	CHECK(getStrConf(BANFILE) == NULL);
	CHECK(getBoolConf(ALLOW_TEXTMESSAGE));
	CHECK(!getBoolConf(ENABLE_BAN));
	CHECK(!getBoolConf(SYNC_BANFILE));
	CHECK(getBoolConf(SHOW_ADDRESSES));
	Conf_deinit();

	unlink(empty);
	free(empty);
}

static void test_config_parsing(const char *banfile)
{
	char config[2048];
	char *path;
	conf_channel_t channel;
	conf_channel_link_t link;

	snprintf(config, sizeof(config),
	         "max_users = 42;\n"
	         "bindport = 12345;\n"
	         "bindport6 = 12346;\n"
	         "ban_length = 60;\n"
	         "banfile = \"%s\";\n"
	         "enable_ban = true;\n"
	         "channels = (\n"
	         "  { name = \"Root\"; parent = \"\"; },\n"
	         "  { name = \"Sub\"; parent = \"Root\"; description = \"desc\";\n"
	         "    password = \"pw\"; noenter = true; silent = true;\n"
	         "    allow_temp = true; position = 7; }\n"
	         ");\n"
	         "channel_links = ( { source = \"Root\"; destination = \"Sub\"; } );\n",
	         banfile);

	path = make_temp_path();
	write_text(path, config);
	Conf_init(path);

	CHECK(getIntConf(MAX_CLIENTS) == 42);
	CHECK(getIntConf(BINDPORT) == 12345);
	CHECK(getIntConf(BINDPORT6) == 12346);
	CHECK(getIntConf(BAN_LENGTH) == 60);
	CHECK_STR(getStrConf(BANFILE), banfile);
	CHECK(getBoolConf(ENABLE_BAN));

	memset(&channel, 0, sizeof(channel));
	CHECK(Conf_getNextChannel(&channel, 0) == 0);
	CHECK_STR(channel.name, "Root");
	CHECK_STR(channel.parent, "");
	CHECK(channel.description == NULL);
	CHECK(channel.password == NULL);
	CHECK(!channel.noenter);
	CHECK(!channel.silent);
	CHECK(!channel.allow_temp);
	CHECK(channel.position == 0);

	CHECK(Conf_getNextChannel(&channel, 1) == 0);
	CHECK_STR(channel.name, "Sub");
	CHECK_STR(channel.parent, "Root");
	CHECK_STR(channel.description, "desc");
	CHECK_STR(channel.password, "pw");
	CHECK(channel.noenter);
	CHECK(channel.silent);
	CHECK(channel.allow_temp);
	CHECK(channel.position == 7);

	CHECK(Conf_getNextChannel(&channel, 2) == -1);

	memset(&link, 0, sizeof(link));
	CHECK(Conf_getNextChannelLink(&link, 0) == 0);
	CHECK_STR(link.source, "Root");
	CHECK_STR(link.destination, "Sub");
	CHECK(Conf_getNextChannelLink(&link, 1) == -1);

	Conf_deinit();
	unlink(path);
	free(path);
}

static void test_ban_lifecycle(const char *banfile)
{
	client_t client;
	client_t other;
	struct sockaddr_storage different;
	message_t *list;

	memset(&client, 0, sizeof(client));
	memset(&other, 0, sizeof(other));
	memset(client.hash, 0xaa, sizeof(client.hash));
	memset(other.hash, 0xaa, sizeof(other.hash));
	fill_ipv4(&client.remote_tcp, "192.0.2.10");
	client.username = "bob";
	client.sessionId = 1;

	unlink(banfile);
	Ban_init();

	Ban_UserBan(&client, "test ban");
	CHECK(Ban_isBanned(&client));
	CHECK(Ban_isBannedAddr(&client.remote_tcp));

	other.hash[0] ^= 0x01;
	CHECK(!Ban_isBanned(&other));

	different = client.remote_tcp;
	((struct sockaddr_in *)&different)->sin_addr.s_addr ^= 1;
	CHECK(!Ban_isBannedAddr(&different));

	list = Ban_getBanList();
	CHECK(list != NULL);
	if (list != NULL) {
		CHECK(list->payload.banList->n_bans == 1);
		Msg_free(list);
	}

	/* Ban_deinit() saves the ban list and clears it. */
	Ban_deinit();
	CHECK(access(banfile, R_OK) == 0);

	/* Hash-based bans must survive a save/read round trip. */
	Ban_init();
	CHECK(Ban_isBanned(&client));
	Ban_clearBanList();
	Ban_deinit();

	/* Expired entries are removed by the janitor. */
	write_text(banfile,
	           "0000000000000000000000000000000000000000,"
	           "192.0.2.99,32,1,1,old,expired\n");
	Ban_init();
	list = Ban_getBanList();
	CHECK(list != NULL);
	if (list != NULL) {
		CHECK(list->payload.banList->n_bans == 1);
		Msg_free(list);
	}
	Ban_pruneBanned();
	list = Ban_getBanList();
	CHECK(list != NULL);
	if (list != NULL) {
		CHECK(list->payload.banList->n_bans == 0);
		Msg_free(list);
	}
	Ban_clearBanList();
	Ban_deinit();

	/* A truncated line stops parsing; valid lines before it are kept. */
	write_text(banfile,
	           "0000000000000000000000000000000000000000,"
	           "192.0.2.1,32,1,0,first,reason\n"
	           "too,few,fields\n"
	           "0000000000000000000000000000000000000000,"
	           "192.0.2.2,32,1,0,second,reason\n");
	Ban_init();
	list = Ban_getBanList();
	CHECK(list != NULL);
	if (list != NULL) {
		CHECK(list->payload.banList->n_bans == 1);
		Msg_free(list);
	}
	Ban_clearBanList();
	Ban_deinit();
}

int main(void)
{
	char *banfile = make_temp_path();
	char config[1024];
	char *config_path;

	snprintf(config, sizeof(config),
	         "max_users = 20;\n"
	         "ban_length = 60;\n"
	         "banfile = \"%s\";\n"
	         "enable_ban = true;\n",
	         banfile);
	config_path = make_temp_path();
	write_text(config_path, config);

	RUN_TEST(test_config_defaults);
	RUN_TEST(test_config_parsing, banfile);

	Conf_init(config_path);
	RUN_TEST(test_ban_lifecycle, banfile);
	RUN_TEST(test_ipv6_subnet_ban);
	Conf_deinit();

	unlink(config_path);
	free(config_path);
	unlink(banfile);
	free(banfile);
	TEST_END();
}
