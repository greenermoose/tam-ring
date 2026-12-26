/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for tam-ring.ini parsing and printenv.
 */
#include "config.h"
#include "printenv.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static const char *good =
	"# a comment\n"
	"[storage]\n"
	"backend = gpg\n"
	"gpg_recipient = Some One <one@example.com>\n"
	"\n"
	"[general]\n"
	"refresh_before_expiry = 2m\n"
	"http_listen = 127.0.0.1:8765\n"
	"\n"
	"[account.work@example.com]\n"
	"auth_uri = https://auth.example.com/authorize\n"
	"token_uri = https://auth.example.com/token\n"
	"client_id = abc123\n"
	"client_secret = TOPSECRET-42\n"
	"scopes = mail offline_access\n"
	"redirect_uri = http://127.0.0.1:8765/\n"
	"login_hint = work@example.com\n"
	"\n"
	"[account.home]\n"
	"auth_uri = https://h.example.org/a\n"
	"token_uri = https://h.example.org/t\n"
	"client_id_cmd = pass show oauth/id\n"
	"refresh_before_expiry = 30\n";

/* Parse text; the error (if any) in err. */
static int parse(const char *text, struct ring_config *cfg, char *err,
                 size_t errlen)
{
	err[0] = '\0';
	ring_config_init(cfg);
	return ring_config_parse(text, cfg, err, errlen);
}

static void test_kind(void)
{
	struct ring_config cfg;
	char err[256];
	CHECK(parse("[account.a]\nkind = password\n[account.b]\n"
	            "kind = oauth2\nauth_uri = https://e.com/a\n"
	            "token_uri = https://e.com/t\nclient_id = x\n",
	            &cfg, err, sizeof err) == 0);
	CHECK(cfg.n_accounts == 2 &&
	      cfg.accounts[0].kind == RING_KIND_PASSWORD &&
	      cfg.accounts[1].kind == RING_KIND_OAUTH2);
	ring_config_free(&cfg);

	/* Every OAuth2 key is refused, whichever line comes first. */
	static const char *const keys[] = {
		"auth_uri = https://e.com/a", "token_uri = https://e.com/t",
		"client_id = x", "client_id_cmd = x", "client_secret = HUSH",
		"client_secret_cmd = x", "scopes = x",
		"redirect_uri = http://localhost/", "login_hint = x",
		"refresh_before_expiry = 5",
	};
	for (size_t i = 0; i < sizeof keys / sizeof keys[0]; i++) {
		char text[200], quoted[40];
		snprintf(quoted, sizeof quoted, "'%.*s'",
		         (int)strcspn(keys[i], " "), keys[i]);
		snprintf(text, sizeof text, "[account.a]\n%s\nkind = password\n",
		         keys[i]);
		CHECK(parse(text, &cfg, err, sizeof err) < 0);
		CHECK(strstr(err, "password account") && strstr(err, quoted));
		CHECK(!strstr(err, "HUSH"));
		ring_config_free(&cfg);
	}

	CHECK(parse("[account.a]\nkind = imap\n", &cfg, err, sizeof err) < 0);
	CHECK(strstr(err, "must be oauth2 or password") != NULL);
	ring_config_free(&cfg);
	CHECK(parse("[account.a]\nkind = password\nkind = password\n", &cfg,
	            err, sizeof err) < 0);
	CHECK(strstr(err, "given twice") != NULL);
	ring_config_free(&cfg);
	CHECK(parse("[account.a]\nkind = password\npassword = HUSH\n", &cfg,
	            err, sizeof err) < 0);
	CHECK(strstr(err, "tam-ring password a") && !strstr(err, "HUSH"));
	ring_config_free(&cfg);
}

static void test_good(void)
{
	struct ring_config cfg;
	char err[256] = "";
	ring_config_init(&cfg);
	CHECK(ring_config_parse(good, &cfg, err, sizeof err) == 0);
	if (err[0])
		fprintf(stderr, "unexpected error: %s\n", err);
	CHECK(cfg.backend == RING_BACKEND_GPG && cfg.backend_set);
	CHECK(cfg.gpg_recipient &&
	      strcmp(cfg.gpg_recipient, "Some One <one@example.com>") == 0);
	CHECK(cfg.refresh_before_expiry == 120);
	CHECK(cfg.http_listen && strcmp(cfg.http_listen, "127.0.0.1:8765") == 0);
	CHECK(cfg.n_accounts == 2);
	if (cfg.n_accounts == 2) {
		struct ring_account *w = &cfg.accounts[0];
		struct ring_account *h = &cfg.accounts[1];
		CHECK(strcmp(w->name, "work@example.com") == 0);
		CHECK(strcmp(w->client_secret, "TOPSECRET-42") == 0);
		CHECK(strcmp(w->scopes, "mail offline_access") == 0);
		CHECK(ring_account_refresh(&cfg, w) == 120);
		CHECK(strcmp(h->client_id_cmd, "pass show oauth/id") == 0);
		CHECK(ring_account_refresh(&cfg, h) == 30);
	}

	/* printenv shows the settings and hides the secret. */
	char *text = NULL;
	size_t len = 0;
	FILE *out = open_memstream(&text, &len);
	CHECK(out != NULL);
	if (out) {
		struct ring_env env = { "9.9.9", "/c/tam-ring.ini", true, "/s" };
		ring_printenv(out, &env, &cfg);
		fclose(out);
		CHECK(strstr(text, "version = 9.9.9\n") != NULL);
		CHECK(strstr(text, "backend = gpg\n") != NULL);
		CHECK(strstr(text, "[account.work@example.com]\n") != NULL);
		CHECK(strstr(text, "client_secret = (set, hidden)\n") != NULL);
		CHECK(strstr(text, "TOPSECRET") == NULL);
		CHECK(strstr(text, "refresh_before_expiry = 30s\n") != NULL);
		free(text);
	}

	ring_config_free(&cfg);
	CHECK(cfg.n_accounts == 0 && cfg.accounts == NULL);
}

static void test_defaults(void)
{
	struct ring_config cfg;
	char err[256];
	ring_config_init(&cfg);
	CHECK(ring_config_parse("", &cfg, err, sizeof err) == 0);
	CHECK(cfg.backend == RING_BACKEND_GPG && !cfg.backend_set);
	CHECK(cfg.refresh_before_expiry == RING_REFRESH_DEFAULT);
	CHECK(!cfg.refresh_set);
	CHECK(cfg.n_accounts == 0);
	ring_config_free(&cfg);

	ring_config_init(&cfg);
	CHECK(ring_config_parse("[general]\nhttp_listen = [::1]:8765\n", &cfg,
	                        err, sizeof err) == 0);
	ring_config_free(&cfg);
}

/* The text must be refused with an error containing `want`, and the
 * error must not repeat the secret value "XSECRETX". */
static void refused(const char *text, const char *want)
{
	struct ring_config cfg;
	char err[256] = "";
	ring_config_init(&cfg);
	int rc = ring_config_parse(text, &cfg, err, sizeof err);
	if (rc == 0 || !strstr(err, want) || strstr(err, "XSECRETX")) {
		fprintf(stderr, "refused(\"%s\"): rc=%d err=\"%s\", want \"%s\"\n",
		        text, rc, err, want);
		failures++;
	}
	ring_config_free(&cfg);
}

#define ACCT "[account.a]\nauth_uri = https://x/a\ntoken_uri = https://x/t\n"

static void test_refusals(void)
{
	refused("key = 1\n", "outside any [section]");
	refused("[nope]\nkey = 1\n", "unknown section [nope]");
	refused("[general]\ncolour = blue\n", "unknown key 'colour'");
	refused("[storage]\nbackend = rot13\n", "must be gpg or secret-tool");
	refused("[storage]\nbackend = age\n", "age is not supported");
	refused("[storage]\nbackend = gpg\nbackend = gpg\n", "given twice");
	refused("[storage]\ngpg_recipient = a\ngpg_recipient = b\n",
	        "given twice");
	refused("[general]\nrefresh_before_expiry = soon\n", "must be seconds");
	refused("[general]\nrefresh_before_expiry = 2d\n", "must be seconds");
	refused("[general]\nrefresh_before_expiry = 25h\n", "up to one day");
	refused("[general]\nhttp_listen = localhost\n", "host:port");
	refused("[general]\nhttp_listen = localhost:99999\n", "bad port");
	refused("[general]\nhttp_listen = ::1:80\n", "[address]:port");
	refused("[general]\nthis line has no equals\n", "line 2: not a");
	refused("[account.bad/name]\nclient_id = x\n", "account name");
	refused("[account..hidden]\nclient_id = x\n", "account name");
	refused(ACCT "client_id = x\nclient_id = y\n", "'client_id' is given");
	refused("[account.a]\nauth_uri = http://x/a\n", "https://");
	refused("[account.a]\nauth_uri = https:///a\n", "no host");
	refused("[account.a]\ntoken_uri = https://x/t#frag\n", "#fragment");
	refused("[account.a]\ntoken_uri = https://x/ t\n", "spaces");
	refused("[account.a]\nclient_id =\n", "has no value");
	refused("[account.a]\nclient_secret = XSECRETX \x01\n", "control");
	refused("[account.a]\nredirect_uri = http://evil.example/\n",
	        "http://localhost");
	refused("[account.a]\nredirect_uri = http://localhost.evil/\n",
	        "must be localhost");
	refused("[account.a]\nredirect_uri = http://127.0.0.1:0/\n", "bad port");
	refused("[account.a]\nrefresh_before_expiry = x\n", "must be seconds");
	refused("[account.a]\nshoe_size = 9\n", "unknown key 'shoe_size'");
	refused("[account.a]\nclient_id = x\n", "needs auth_uri and token_uri");
	refused(ACCT, "exactly one of client_id");
	refused(ACCT "client_id = x\nclient_id_cmd = y\n", "exactly one");
	refused(ACCT "client_id = x\nclient_secret = XSECRETX\n"
	        "client_secret_cmd = pass x\n", "sets both client_secret");
}

static void test_durations(void)
{
	long v = -1;
	CHECK(ring_parse_duration("0", &v) == 0 && v == 0);
	CHECK(ring_parse_duration("90", &v) == 0 && v == 90);
	CHECK(ring_parse_duration("90s", &v) == 0 && v == 90);
	CHECK(ring_parse_duration("5m", &v) == 0 && v == 300);
	CHECK(ring_parse_duration("24h", &v) == 0 && v == 86400);
	CHECK(ring_parse_duration("86401", &v) < 0);
	CHECK(ring_parse_duration("-1", &v) < 0);
	CHECK(ring_parse_duration("1 m", &v) < 0);
	CHECK(ring_parse_duration("99999999999999999999", &v) < 0);
	CHECK(ring_parse_duration("", &v) < 0);
}

int main(void)
{
	test_good();
	test_kind();
	test_defaults();
	test_refusals();
	test_durations();
	if (failures) {
		fprintf(stderr, "test_config: %d failure(s)\n", failures);
		return 1;
	}
	printf("test_config: all passed\n");
	return 0;
}
