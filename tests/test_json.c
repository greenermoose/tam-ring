/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the token-response reader.
 */
#include "check.h"
#include "json.h"

#include <stdlib.h>
#include <string.h>

static int parse(const char *text, struct ring_token_response *r, char *err,
                 size_t errlen)
{
	return ring_token_response_parse(text, strlen(text), r, err, errlen);
}

static void test_google_like(void)
{
	struct ring_token_response r;
	char err[200] = "";
	const char *text =
		"{\n"
		"  \"access_token\": \"ya29.AAA-bbb_ccc\",\n"
		"  \"expires_in\": 3599,\n"
		"  \"refresh_token\": \"1//0gXYZ\",\n"
		"  \"scope\": \"https://mail.google.com/\",\n"
		"  \"token_type\": \"Bearer\",\n"
		"  \"id_token\": \"eyJhbGciOi.x.y\"\n"
		"}\n";
	CHECK(parse(text, &r, err, sizeof err) == 0);
	CHECK(r.access_token && strcmp(r.access_token, "ya29.AAA-bbb_ccc") == 0);
	CHECK(r.refresh_token && strcmp(r.refresh_token, "1//0gXYZ") == 0);
	CHECK(r.scope && strcmp(r.scope, "https://mail.google.com/") == 0);
	CHECK(r.token_type && strcmp(r.token_type, "Bearer") == 0);
	CHECK(r.has_expires_in && r.expires_in == 3599);
	CHECK(!r.error);
	ring_token_response_free(&r);
}

static void test_microsoft_like(void)
{
	struct ring_token_response r;
	char err[200] = "";
	/* Extra members of every kind are checked and skipped. */
	const char *text =
		"{\"token_type\":\"Bearer\",\"scope\":\"IMAP.AccessAsUser.All\","
		"\"expires_in\":\"4249\",\"ext_expires_in\":4249,"
		"\"access_token\":\"eyJ0\\u00e9\\ud83d\\ude00\\/x\","
		"\"nested\":{\"a\":[1,-2.5e3,true,false,null,{\"b\":\"c\"}]},"
		"\"refresh_token\":\"M.C\\\"q\\\\\"}";
	CHECK(parse(text, &r, err, sizeof err) == 0);
	if (err[0])
		fprintf(stderr, "unexpected: %s\n", err);
	CHECK(r.has_expires_in && r.expires_in == 4249);
	CHECK(r.access_token &&
	      strcmp(r.access_token, "eyJ0\xc3\xa9\xf0\x9f\x98\x80/x") == 0);
	CHECK(r.refresh_token && strcmp(r.refresh_token, "M.C\"q\\") == 0);
	ring_token_response_free(&r);
}

static void test_error_response(void)
{
	struct ring_token_response r;
	char err[200] = "";
	CHECK(parse("{\"error\":\"invalid_grant\",\"error_description\":"
	            "\"Token has been expired or revoked.\"}", &r, err,
	            sizeof err) == 0);
	CHECK(r.error && strcmp(r.error, "invalid_grant") == 0);
	CHECK(r.error_description != NULL);
	CHECK(!r.access_token);
	ring_token_response_free(&r);

	CHECK(parse("{\"device_code\":\"d\",\"interval\":5}", &r, err,
	            sizeof err) == 0);
	CHECK(r.has_interval && r.interval == 5);
	ring_token_response_free(&r);

	CHECK(parse(" {} ", &r, err, sizeof err) == 0);
	ring_token_response_free(&r);
}

/* Refused, with an error that never repeats the secret "XSECRETX". */
static void refused(const char *text, const char *want)
{
	struct ring_token_response r;
	char err[200] = "";
	int rc = parse(text, &r, err, sizeof err);
	if (rc == 0 || !strstr(err, want) || strstr(err, "XSECRETX")) {
		fprintf(stderr, "refused(%s): rc=%d err=\"%s\", want \"%s\"\n",
		        text, rc, err, want);
		failures++;
	}
	ring_token_response_free(&r);
}

static void test_refusals(void)
{
	refused("", "not a JSON object");
	refused("[1]", "not a JSON object");
	refused("\"XSECRETX\"", "not a JSON object");
	refused("{\"access_token\":\"XSECRETX\"", "missing");
	refused("{\"access_token\":\"XSECRETX\",}", "not a string");
	refused("{\"access_token\":\"XSECRETX\"} x", "text follows");
	refused("{\"access_token\":\"XSECRETX", "not closed");
	refused("{\"access_token\":\"XSE\nCRETX\"}", "control character");
	refused("{\"access_token\":\"XSECRETX\\q\"}", "unknown escape");
	refused("{\"access_token\":\"\\u12\"}", "non-hex");
	refused("{\"access_token\":\"a\\u0000b\"}", "\\u0000");
	refused("{\"access_token\":\"\\ud800\"}", "lone high");
	refused("{\"access_token\":\"\\udc00\"}", "lone low");
	refused("{\"access_token\":\"\\ud800\\u0041\"}", "bad surrogate");
	refused("{\"access_token\":\"a\",\"access_token\":\"XSECRETX\"}",
	        "repeated");
	refused("{\"expires_in\":1,\"expires_in\":2}", "repeated");
	refused("{\"access_token\":5}", "not a string");
	refused("{\"expires_in\":-1}", "whole number");
	refused("{\"expires_in\":1.5}", "whole number");
	refused("{\"expires_in\":\"12x\"}", "whole number");
	refused("{\"expires_in\":\"\"}", "whole number");
	refused("{\"expires_in\":99999999999999999999}", "too large");
	refused("{\"expires_in\":315360001}", "too large");
	refused("{\"x\":01}", "missing");
	refused("{\"x\":tru}", "not valid JSON");
	refused("{\"x\":1.}", "after '.'");
	refused("{\"x\" 1}", "no ':'");
	refused("{1:2}", "not a string");

	char deep[200] = "{\"x\":";
	for (int i = 0; i < 20; i++)
		strcat(deep, "[");
	refused(deep, "nested too deeply");

	size_t big = RING_JSON_MAX + 10;
	char *huge = malloc(big + 1);
	CHECK(huge != NULL);
	if (huge) {
		memset(huge, ' ', big);
		huge[0] = '{';
		huge[big - 1] = '}';
		huge[big] = '\0';
		refused(huge, "larger than 64 KiB");
		free(huge);
	}

	struct ring_token_response r;
	char err[200];
	CHECK(ring_token_response_parse("{}\0x", 4, &r, err, sizeof err) < 0);
	CHECK(strstr(err, "NUL") != NULL);
	ring_token_response_free(&r);
}

int main(void)
{
	test_google_like();
	test_microsoft_like();
	test_error_response();
	test_refusals();
	return finish("test_json");
}
