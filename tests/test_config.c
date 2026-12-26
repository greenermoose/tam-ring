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

/* printenv's text for cfg; the caller frees it. */
static char *printed(const struct ring_config *cfg)
{
	char *text = NULL;
	size_t len = 0;
	FILE *out = open_memstream(&text, &len);
	if (!out)
		return NULL;
	struct ring_env env = { "9.9.9", "/c/tam-ring.ini", true, NULL };
	ring_printenv(out, &env, cfg);
	fclose(out);
	return text;
}

static bool same(const char *a, const char *b)
{
	return a && b && strcmp(a, b) == 0;
}

/* The values Google publishes, written out again here on purpose: a
 * mistake in the table must not also change the test. */
#define G_AUTH  "https://accounts.google.com/o/oauth2/v2/auth"
#define G_TOKEN "https://oauth2.googleapis.com/token"
#define G_SCOPE "https://mail.google.com/"

static void test_google(void)
{
	struct ring_config cfg;
	char err[256];

	/* The provider may come first or last. */
	static const char *const orders[] = {
		"[account.g]\nprovider = google\nclient_id = id\n"
		"client_secret = HUSH\nlogin_hint = me@example.com\n",
		"[account.g]\nclient_id = id\nclient_secret = HUSH\n"
		"login_hint = me@example.com\nprovider = google\n",
	};
	for (size_t i = 0; i < sizeof orders / sizeof orders[0]; i++) {
		CHECK(parse(orders[i], &cfg, err, sizeof err) == 0);
		CHECK(cfg.n_accounts == 1);
		if (cfg.n_accounts == 1) {
			struct ring_account *a = &cfg.accounts[0];
			CHECK(a->provider == RING_PROVIDER_GOOGLE);
			CHECK(a->kind == RING_KIND_OAUTH2);
			CHECK(same(a->auth_uri, G_AUTH));
			CHECK(same(a->token_uri, G_TOKEN));
			CHECK(same(a->scopes, G_SCOPE));
			CHECK(same(a->client_id, "id"));
			CHECK(same(a->login_hint, "me@example.com"));
			CHECK(!a->redirect_uri);
		}
		char *text = printed(&cfg);
		CHECK(text != NULL);
		if (text) {
			CHECK(strstr(text, "provider = google\n"));
			CHECK(strstr(text, "kind = oauth2 (from provider)\n"));
			CHECK(strstr(text, "auth_uri = " G_AUTH
			                   " (from provider)\n"));
			CHECK(strstr(text, "token_uri = " G_TOKEN
			                   " (from provider)\n"));
			CHECK(strstr(text, "scopes = " G_SCOPE
			                   " (from provider)\n"));
			CHECK(strstr(text, "HUSH") == NULL);
			free(text);
		}
		ring_config_free(&cfg);
	}

	/* Your own scopes replace the preset's. */
	CHECK(parse("[account.g]\nscopes = one two\nprovider = google\n"
	            "client_id = id\nkind = oauth2\n", &cfg, err,
	            sizeof err) == 0);
	CHECK(cfg.n_accounts == 1 && same(cfg.accounts[0].scopes, "one two"));
	char *text = printed(&cfg);
	CHECK(text && strstr(text, "scopes = one two\n"));
	CHECK(text && strstr(text, "kind = oauth2\n"));
	free(text);
	ring_config_free(&cfg);

	/* A Google app password takes no OAuth2 values. */
	CHECK(parse("[account.g]\nprovider = google\nkind = password\n", &cfg,
	            err, sizeof err) == 0);
	CHECK(cfg.n_accounts == 1 &&
	      cfg.accounts[0].kind == RING_KIND_PASSWORD &&
	      !cfg.accounts[0].auth_uri && !cfg.accounts[0].token_uri &&
	      !cfg.accounts[0].scopes);
	ring_config_free(&cfg);
}

static void test_yahoo(void)
{
	struct ring_config cfg;
	char err[256];
	static const char *const same_account[] = {
		"[account.y]\nprovider = yahoo\n",
		"[account.y]\nprovider = yahoo\nkind = password\n",
		"[account.y]\nkind = password\nprovider = yahoo\n",
	};
	for (size_t i = 0; i < sizeof same_account / sizeof same_account[0];
	     i++) {
		CHECK(parse(same_account[i], &cfg, err, sizeof err) == 0);
		CHECK(cfg.n_accounts == 1 &&
		      cfg.accounts[0].provider == RING_PROVIDER_YAHOO &&
		      cfg.accounts[0].kind == RING_KIND_PASSWORD &&
		      !cfg.accounts[0].auth_uri && !cfg.accounts[0].scopes);
		char *text = printed(&cfg);
		CHECK(text && strstr(text, "provider = yahoo\n"));
		CHECK(text && strstr(text, i == 0
		      ? "kind = password (from provider)\n"
		      : "kind = password\n"));
		free(text);
		ring_config_free(&cfg);
	}

	/* An account that names no provider is as it was. */
	CHECK(parse("[account.y]\nprovider = yahoo\n[account.o]\n"
	            "auth_uri = https://e.com/a\ntoken_uri = https://e.com/t\n"
	            "client_id = x\n", &cfg, err, sizeof err) == 0);
	CHECK(cfg.n_accounts == 2 &&
	      cfg.accounts[1].provider == RING_PROVIDER_NONE &&
	      cfg.accounts[1].kind == RING_KIND_OAUTH2 &&
	      !cfg.accounts[1].scopes);
	char *text = printed(&cfg);
	CHECK(text && strstr(text, "kind = oauth2 (default)\n"));
	CHECK(text && strstr(text, "auth_uri = https://e.com/a\n"));
	free(text);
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

#define GOOG "[account.a]\nprovider = google\n"
#define YAHOO "[account.a]\nprovider = yahoo\n"
	refused("[account.a]\nprovider = gmail\n", "must be google or yahoo");
	refused("[account.a]\nprovider =\n", "must be google or yahoo");
	refused(GOOG "provider = yahoo\n", "'provider' is given twice");
	refused(GOOG, "exactly one of client_id");
	refused(GOOG "client_id = x\nauth_uri = https://x/a\n",
	        "already sets 'auth_uri'");
	refused("[account.a]\ntoken_uri = https://x/t\nclient_id = x\n"
	        "client_secret = XSECRETX\nprovider = google\n",
	        "already sets 'token_uri'");
	refused(GOOG "kind = password\nclient_id = x\n", "'client_id'");
	refused(GOOG "kind = password\nscopes = x\n", "'scopes'");
	refused(YAHOO "kind = oauth2\nclient_id = x\n", "use an app password");
	refused(YAHOO "kind = oauth2\n" "auth_uri = https://x/a\n"
	        "token_uri = https://x/t\nclient_id = x\n",
	        "use an app password");
	refused(YAHOO "client_id = x\n", "'client_id'");
	refused(YAHOO "client_secret = XSECRETX\n", "'client_secret'");
	refused(YAHOO "login_hint = x\n", "'login_hint'");
	refused(YAHOO "refresh_before_expiry = 5\n", "refresh_before_expiry");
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
	test_google();
	test_yahoo();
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
