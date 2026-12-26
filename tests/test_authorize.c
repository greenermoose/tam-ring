/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the authorization URL (plans/P03, 0.3.2): its exact
 * fields, percent-encoding, port substitution and size refusal.
 */
#include "authorize.h"
#include "check.h"
#include "pkce.h"

#include <stdlib.h>
#include <string.h>

static const char full_config[] =
	"[account.work]\n"
	"auth_uri = https://auth.example.com/authorize?aud=mail\n"
	"token_uri = https://auth.example.com/token\n"
	"client_id = id-123\n"
	"client_secret = SEKRIT-s3cr3t-value\n"
	"scopes = https://mail.example.com/ offline_access\n"
	"redirect_uri = http://127.0.0.1/cb\n"
	"login_hint = user+tag@example.com\n";

static const char plain_config[] =
	"[account.work]\n"
	"auth_uri = https://auth.example.com/authorize\n"
	"token_uri = https://auth.example.com/token\n"
	"client_id = id-123\n";

static struct ring_account *parse_account(const char *text,
                                          struct ring_config *cfg)
{
	char err[200] = "";
	ring_config_init(cfg);
	CHECK(ring_config_parse(text, cfg, err, sizeof err) == 0);
	if (cfg->n_accounts == 0)
		return NULL;
	return &cfg->accounts[0];
}

static void setup_pkce(struct ring_pkce *p)
{
	memset(p, 0, sizeof *p);
	snprintf(p->challenge, sizeof p->challenge, "ch-_test");
}

static void test_full_url(void)
{
	struct ring_config cfg;
	struct ring_account *a = parse_account(full_config, &cfg);
	CHECK(a != NULL);
	if (!a) {
		ring_config_free(&cfg);
		return;
	}
	struct ring_pkce p;
	setup_pkce(&p);
	char *url = NULL;
	size_t len = 0;
	char err[256] = "";
	CHECK(ring_auth_url(a, &p, "STATE123", "127.0.0.1:43210", "/cb",
	                    false, &url, &len, err, sizeof err) == 0);
	if (url) {
		const char *want =
			"https://auth.example.com/authorize?aud=mail"
			"&response_type=code&client_id=id-123"
			"&redirect_uri=http%3A%2F%2F127.0.0.1%3A43210%2Fcb"
			"&scope=https%3A%2F%2Fmail.example.com%2F%20"
			"offline_access&state=STATE123"
			"&code_challenge=ch-_test"
			"&code_challenge_method=S256"
			"&login_hint=user%2Btag%40example.com";
		CHECK(strcmp(url, want) == 0);
		CHECK(len == strlen(want));
		CHECK(strstr(url, "SEKRIT") == NULL);
		CHECK(strstr(url, "code_verifier") == NULL);
		free(url);
	} else {
		fprintf(stderr, "full URL: %s\n", err);
	}
	ring_config_free(&cfg);
}

/* A Gmail account that gives only the user's own values. */
static void test_google_url(void)
{
	struct ring_config cfg;
	struct ring_account *a = parse_account(
		"[account.gmail]\nprovider = google\nclient_id = id-123\n"
		"client_secret = SEKRIT\nlogin_hint = me@example.com\n", &cfg);
	CHECK(a != NULL);
	if (a) {
		struct ring_pkce p;
		setup_pkce(&p);
		char *url = NULL;
		char err[256] = "";
		CHECK(ring_auth_url(a, &p, "S", "127.0.0.1:43210", "/", false,
		                    &url, NULL, err, sizeof err) == 0);
		CHECK(url && strcmp(url,
			"https://accounts.google.com/o/oauth2/v2/auth"
			"?response_type=code&client_id=id-123"
			"&redirect_uri=http%3A%2F%2F127.0.0.1%3A43210%2F"
			"&scope=https%3A%2F%2Fmail.google.com%2F&state=S"
			"&code_challenge=ch-_test&code_challenge_method=S256"
			"&login_hint=me%40example.com") == 0);
		free(url);
	}
	ring_config_free(&cfg);
}

static void test_plain_and_nohint(void)
{
	struct ring_config cfg;
	struct ring_account *a = parse_account(plain_config, &cfg);
	CHECK(a != NULL);
	if (!a) {
		ring_config_free(&cfg);
		return;
	}
	struct ring_pkce p;
	setup_pkce(&p);
	char *url = NULL;
	char err[256] = "";
	CHECK(ring_auth_url(a, &p, "state", "127.0.0.1:1", "/", false,
	                    &url, NULL, err, sizeof err) == 0);
	if (url) {
		CHECK(strstr(url,
		     "https://auth.example.com/authorize?response_type=code")
		      != NULL);
		CHECK(strstr(url, "redirect_uri=http%3A%2F%2F127.0.0.1%3A1%2F")
		      != NULL);
		free(url);
	}
	url = NULL;
	CHECK(ring_auth_url(a, &p, "state", "127.0.0.1:1", "/", true,
	                    &url, NULL, err, sizeof err) == 0);
	if (url) {
		CHECK(strstr(url, "login_hint=") == NULL);
		free(url);
	}

	/* An auth_uri that already ends with '?' needs no separator. */
	char *saved_uri = a->auth_uri;
	a->auth_uri = strdup("https://auth.example.com/authorize?");
	CHECK(a->auth_uri != NULL);
	url = NULL;
	CHECK(ring_auth_url(a, &p, "state", "127.0.0.1:1", "/", true,
	                    &url, NULL, err, sizeof err) == 0);
	if (url) {
		CHECK(strstr(url, "authorize?response_type=code") != NULL);
		CHECK(strstr(url, "?&") == NULL);
		free(url);
	}
	free(a->auth_uri);
	a->auth_uri = saved_uri;
	ring_config_free(&cfg);
}

static void test_size_and_refusals(void)
{
	struct ring_config cfg;
	struct ring_account *a = parse_account(plain_config, &cfg);
	CHECK(a != NULL);
	if (!a) {
		ring_config_free(&cfg);
		return;
	}
	struct ring_pkce p;
	setup_pkce(&p);
	char *big = malloc(RING_AUTH_URL_MAX + 1);
	CHECK(big != NULL);
	if (big) {
		memset(big, 'A', RING_AUTH_URL_MAX);
		big[RING_AUTH_URL_MAX] = '\0';
		char *url = (char *)"untouched";
		char err[256] = "";
		CHECK(ring_auth_url(a, &p, big, "127.0.0.1:1", "/", false,
		                    &url, NULL, err, sizeof err) < 0);
		CHECK(url == NULL);
		CHECK(strstr(err, "longer than") != NULL);
		free(big);
	}

	char err[256] = "";
	CHECK(ring_auth_url(NULL, &p, "s", "127.0.0.1:1", "/", false,
	                    NULL, NULL, err, sizeof err) < 0);
	CHECK(ring_auth_url(a, &p, "s", NULL, "/", false,
	                    NULL, NULL, err, sizeof err) < 0);
	CHECK(ring_auth_url(a, &p, "s", "127.0.0.1:1", "/", false,
	                    NULL, NULL, err, sizeof err) < 0);
	CHECK(ring_find_account(&cfg, "work") == a);
	CHECK(ring_find_account(&cfg, "other") == NULL);
	ring_config_free(&cfg);
}

int main(void)
{
	test_full_url();
	test_google_url();
	test_plain_and_nohint();
	test_size_and_refusals();
	return finish("test_authorize");
}
