/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for PKCE (RFC 7636) and the state value.
 */
#include "check.h"
#include "pkce.h"

#include <stdio.h>
#include <string.h>

static bool b64url_char(char c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '_';
}

static void check_b64url(const char *s)
{
	CHECK(strlen(s) == RING_PKCE_LEN);
	size_t i;
	for (i = 0; s[i] != '\0'; i++)
		CHECK(b64url_char(s[i]));
}

static void test_rfc7636(void)
{
	/* RFC 7636 appendix B. */
	const char *verifier = "dBjftJeZ4CVP-mB92K27uhbUJU1p1r_wW1gFWFOEjXk";
	const char *want = "E9Melhoa2OwvFrEMTJguCHaoeK1t8URWbuGJSstw-cM";
	char out[RING_PKCE_LEN + 1] = "";
	char err[160] = "";
	int rc = ring_pkce_challenge(verifier, out, sizeof out, err, sizeof err);
	CHECK(rc == 0);
	if (rc < 0)
		fprintf(stderr, "rfc7636 challenge: %s\n", err);
	CHECK(strcmp(out, want) == 0);
}

static void test_make(void)
{
	struct ring_pkce prev = { .verifier = "", .challenge = "" };
	char err[160] = "";
	int n;
	for (n = 0; n < 8; n++) {
		struct ring_pkce p = { .verifier = "", .challenge = "" };
		CHECK(ring_pkce_make(&p, err, sizeof err) == 0);
		check_b64url(p.verifier);
		check_b64url(p.challenge);
		CHECK(strcmp(p.verifier, p.challenge) != 0);
		CHECK(strcmp(p.verifier, prev.verifier) != 0);
		CHECK(strcmp(p.challenge, prev.challenge) != 0);

		char out[RING_PKCE_LEN + 1] = "";
		CHECK(ring_pkce_challenge(p.verifier, out, sizeof out, err,
		                          sizeof err) == 0);
		CHECK(strcmp(out, p.challenge) == 0);

		ring_pkce_free(&prev);
		prev = p;
	}
	ring_pkce_free(&prev);
	CHECK(prev.verifier[0] == '\0' && prev.challenge[0] == '\0');
}

static void test_state(void)
{
	char a[RING_PKCE_LEN + 1] = "";
	char b[RING_PKCE_LEN + 1] = "";
	char err[160] = "";
	CHECK(ring_state_make(a, sizeof a, err, sizeof err) == 0);
	CHECK(ring_state_make(b, sizeof b, err, sizeof err) == 0);
	check_b64url(a);
	check_b64url(b);
	CHECK(strcmp(a, b) != 0);

	CHECK(ring_state_matches(a, a));
	CHECK(!ring_state_matches(a, b));

	char c[RING_PKCE_LEN + 1] = "";
	memcpy(c, a, sizeof c);
	c[0] = (a[0] == 'A') ? 'B' : 'A';
	CHECK(!ring_state_matches(a, c));

	c[0] = a[0];
	c[RING_PKCE_LEN - 1] = '\0';
	CHECK(!ring_state_matches(a, c));
	CHECK(!ring_state_matches(a, ""));
	CHECK(!ring_state_matches("", a));
	CHECK(!ring_state_matches(NULL, a));
	CHECK(!ring_state_matches(a, NULL));
}

static void test_refusals(void)
{
	char err[200] = "";
	char out[RING_PKCE_LEN + 1] = "";

	char shortv[RING_PKCE_LEN];
	memset(shortv, 'A', sizeof shortv - 1);
	shortv[sizeof shortv - 1] = '\0';
	CHECK(ring_pkce_challenge(shortv, out, sizeof out, err,
	                          sizeof err) < 0);
	CHECK(err[0] != '\0');

	char longv[RING_VERIFIER_MAX + 2];
	memset(longv, 'A', sizeof longv - 1);
	longv[sizeof longv - 1] = '\0';
	CHECK(ring_pkce_challenge(longv, out, sizeof out, err,
	                          sizeof err) < 0);

	char badv[RING_PKCE_LEN + 1];
	memset(badv, 'A', RING_PKCE_LEN);
	badv[0] = '+';
	badv[RING_PKCE_LEN] = '\0';
	CHECK(ring_pkce_challenge(badv, out, sizeof out, err, sizeof err) < 0);
	CHECK(strstr(err, "+") == NULL);

	char good[RING_PKCE_LEN + 1];
	memset(good, 'A', RING_PKCE_LEN);
	good[RING_PKCE_LEN] = '\0';
	char small[RING_PKCE_LEN];
	CHECK(ring_pkce_challenge(good, small, sizeof small, err,
	                          sizeof err) < 0);

	CHECK(ring_pkce_make(NULL, err, sizeof err) < 0);
	CHECK(ring_state_make(NULL, sizeof out, err, sizeof err) < 0);
	CHECK(ring_state_make(small, sizeof small, err, sizeof err) < 0);
}

int main(void)
{
	test_rfc7636();
	test_make();
	test_state();
	test_refusals();
	return finish("test_pkce");
}
