/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the stored record and the refresh merge rule.
 */
#include "check.h"
#include "record.h"
#include "secret.h"

#include <stdlib.h>
#include <string.h>

static void test_round_trip(void)
{
	struct ring_token t = {
		.access_token = "acc", .refresh_token = "ref",
		.token_type = "Bearer", .scope = "a b",
		.expires_at = 1764355200LL, .obtained_at = 1764351600LL,
	};
	char *text = NULL;
	size_t len = 0;
	char err[160] = "";
	CHECK(ring_token_format(&t, &text, &len, err, sizeof err) == 0);
	CHECK(text && strncmp(text, "tam-ring-state=1\n", 17) == 0);

	struct ring_token back;
	CHECK(ring_token_parse(text, len, &back, err, sizeof err) == 0);
	CHECK(back.access_token && strcmp(back.access_token, "acc") == 0);
	CHECK(back.refresh_token && strcmp(back.refresh_token, "ref") == 0);
	CHECK(back.scope && strcmp(back.scope, "a b") == 0);
	CHECK(back.expires_at == 1764355200LL);
	CHECK(back.obtained_at == 1764351600LL);
	ring_token_free(&back);
	ring_wipe(text, len);
	free(text);

	struct ring_token bad = { .access_token = "a\nb" };
	CHECK(ring_token_format(&bad, &text, &len, err, sizeof err) < 0);
}

static void refused(const char *text, const char *want)
{
	struct ring_token t;
	char err[160] = "";
	int rc = ring_token_parse(text, strlen(text), &t, err, sizeof err);
	if (rc == 0 || !strstr(err, want)) {
		fprintf(stderr, "refused(%s): rc=%d err=\"%s\"\n", text, rc, err);
		failures++;
	}
	ring_token_free(&t);
}

#define TAIL "expires_at=1\nobtained_at=1\n"

static void test_refusals(void)
{
	refused("", "incomplete");
	refused("tam-ring-state=2\naccess_token=a\n" TAIL, "not a version 1");
	refused("access_token=a\n" TAIL, "not a version 1");
	refused("tam-ring-state=1\n" TAIL, "incomplete");
	refused("tam-ring-state=1\naccess_token=a\nexpires_at=1\n", "incomplete");
	refused("tam-ring-state=1\naccess_token=a\naccess_token=b\n" TAIL,
	        "repeats");
	refused("tam-ring-state=1\naccess_token=a\ncolour=x\n" TAIL, "unknown");
	refused("tam-ring-state=1\naccess_token=a\nexpires_at=-5\n"
	        "obtained_at=1\n", "line 3 is bad");
	refused("tam-ring-state=1\naccess_token=a\n" TAIL "x=1", "not ended");
	refused("tam-ring-state=1\nno equals\n", "has no '='");
}

static void test_merge(void)
{
	struct ring_token old = {
		.access_token = "old-acc", .refresh_token = "old-ref",
		.token_type = "Bearer", .scope = "mail",
	};
	struct ring_token_response resp = {
		.access_token = "new-acc", .token_type = "bearer",
		.expires_in = 3600, .has_expires_in = true,
	};
	struct ring_token out;
	char err[160] = "";

	/* No refresh_token in the response: the old one is kept. */
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) == 0);
	CHECK(strcmp(out.access_token, "new-acc") == 0);
	CHECK(out.refresh_token && strcmp(out.refresh_token, "old-ref") == 0);
	CHECK(out.scope && strcmp(out.scope, "mail") == 0);
	CHECK(strcmp(out.token_type, "Bearer") == 0);
	CHECK(out.expires_at == 4600 && out.obtained_at == 1000);
	ring_token_free(&out);

	/* A rotated refresh token replaces the old one. */
	resp.refresh_token = "rotated";
	resp.scope = "mail send";
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) == 0);
	CHECK(strcmp(out.refresh_token, "rotated") == 0);
	CHECK(strcmp(out.scope, "mail send") == 0);
	ring_token_free(&out);

	/* No expires_in: expiry unknown (0). No old record. */
	resp.has_expires_in = false;
	CHECK(ring_token_from_response(&resp, NULL, 1000, &out, err,
	                               sizeof err) == 0);
	CHECK(out.expires_at == 0);
	ring_token_free(&out);

	resp.token_type = "mac";
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) < 0);
	CHECK(strstr(err, "Bearer") != NULL);
	resp.token_type = NULL;
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) < 0);
	resp.token_type = "Bearer";
	resp.access_token = NULL;
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) < 0);
	resp.access_token = "x";
	resp.error = "invalid_grant";
	CHECK(ring_token_from_response(&resp, &old, 1000, &out, err,
	                               sizeof err) < 0);
	CHECK(strstr(err, "refused") != NULL);
}

static void test_password(void)
{
	struct ring_token t = { .password = "ab cd=ef ", .obtained_at = 7 };
	char *text = NULL;
	size_t len = 0;
	char err[160] = "";
	CHECK(ring_token_format(&t, &text, &len, err, sizeof err) == 0);
	struct ring_token back;
	CHECK(ring_token_parse(text, len, &back, err, sizeof err) == 0);
	CHECK(back.password && strcmp(back.password, "ab cd=ef ") == 0);
	CHECK(!back.access_token && back.obtained_at == 7);
	ring_token_free(&back);
	free(text);

	/* Never both kinds, and never a password that cannot be stored. */
	t.access_token = "a";
	CHECK(ring_token_format(&t, &text, &len, err, sizeof err) < 0);
	t.access_token = NULL;
	t.password = "";
	CHECK(ring_token_format(&t, &text, &len, err, sizeof err) < 0);
	t.password = "a\nb";
	CHECK(ring_token_format(&t, &text, &len, err, sizeof err) < 0);
	refused("tam-ring-state=1\npassword=p\naccess_token=a\n" TAIL,
	        "incomplete");
	refused("tam-ring-state=1\npassword=\nexpires_at=0\nobtained_at=1\n",
	        "incomplete");
}

int main(void)
{
	test_round_trip();
	test_refusals();
	test_merge();
	test_password();
	return finish("test_record");
}
