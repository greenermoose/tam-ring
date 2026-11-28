/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the curl wrapper, run against tests/fake-curl.
 * Run from the repository root (make test does).
 */
#include "check.h"
#include "http.h"
#include "json.h"
#include "secret.h"

#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <unistd.h>

static char dir[256];
static char log_path[300], body_path[300];

static void set_body(const char *text)
{
	CHECK(tam_fs_write_atomic(body_path, text, strlen(text), 0, 0600) == 0);
}

static const struct ring_form_field fields[] = {
	{ "grant_type", "refresh_token" },
	{ "refresh_token", "SECRET-refresh \"quoted\" \\ & = +" },
	{ "client_id", "id-123" },
	{ "client_secret", "SECRET-client" },
};

static void test_ok(void)
{
	set_body("{\"access_token\":\"new\",\"token_type\":\"Bearer\","
	         "\"expires_in\":3600}");
	setenv("FAKE_CURL_STATUS", "200", 1);
	int status = 0;
	char *body = NULL;
	size_t len = 0;
	char err[200] = "";
	enum ring_http_result r = ring_http_post_form(
		"https://auth.example.invalid/token", fields, 4, 5, &status, &body,
		&len, err, sizeof err);
	CHECK(r == RING_HTTP_OK);
	if (r != RING_HTTP_OK)
		fprintf(stderr, "error: %s\n", err);
	CHECK(status == 200);
	struct ring_token_response resp;
	CHECK(body && ring_token_response_parse(body, len, &resp, err,
	                                        sizeof err) == 0);
	CHECK(resp.access_token && strcmp(resp.access_token, "new") == 0);
	ring_token_response_free(&resp);
	if (body) {
		ring_wipe(body, len);
		free(body);
	}

	/* The secrets went on stdin, quoted for curl's config parser. */
	size_t n = 0;
	char *cfg = tam_fs_read(log_path, 0, &n);
	CHECK(cfg != NULL);
	if (cfg) {
		CHECK(strstr(cfg, "url = \"https://auth.example.invalid/token\"\n"));
		CHECK(strstr(cfg, "data-urlencode = \"grant_type=refresh_token\"\n"));
		CHECK(strstr(cfg, "data-urlencode = \"refresh_token=SECRET-refresh "
		                  "\\\"quoted\\\" \\\\ & = +\"\n"));
		CHECK(strstr(cfg, "data-urlencode = \"client_secret=SECRET-client\""));
		CHECK(strstr(cfg, "header = \"Accept: application/json\"\n"));
		ring_wipe(cfg, n);
		free(cfg);
	}
}

static void test_statuses(void)
{
	int status = 0;
	char *body = NULL;
	size_t len = 0;
	char err[200] = "";

	/* An OAuth error arrives as a response, with its status. */
	set_body("{\"error\":\"invalid_grant\"}");
	setenv("FAKE_CURL_STATUS", "400", 1);
	CHECK(ring_http_post_form("https://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_OK);
	CHECK(status == 400 && body && strstr(body, "invalid_grant"));
	free(body);

	/* An empty body is fine. */
	set_body("");
	setenv("FAKE_CURL_STATUS", "503", 1);
	CHECK(ring_http_post_form("https://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_OK);
	CHECK(status == 503 && body && len == 0);
	free(body);

	/* No response at all: a transport failure, with curl's reason. */
	setenv("FAKE_CURL_EXIT", "6", 1);
	CHECK(ring_http_post_form("https://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_TRANSPORT);
	CHECK(strstr(err, "Could not resolve host") != NULL);
	CHECK(body == NULL);
	unsetenv("FAKE_CURL_EXIT");

	/* curl reporting status 000 means no response either. */
	setenv("FAKE_CURL_STATUS", "000", 1);
	CHECK(ring_http_post_form("https://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_TRANSPORT);
	setenv("FAKE_CURL_STATUS", "200", 1);
}

static void test_refusals(void)
{
	int status = 0;
	char *body = NULL;
	size_t len = 0;
	char err[200] = "";
	CHECK(ring_http_post_form("http://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_LOCAL);
	const struct ring_form_field bad[] = { { "code", "a\nb" } };
	CHECK(ring_http_post_form("https://a.example.invalid/t", bad, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_LOCAL);
	CHECK(strstr(err, "control character") != NULL);
	const struct ring_form_field eq[] = { { "a=b", "c" } };
	CHECK(ring_http_post_form("https://a.example.invalid/t", eq, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_LOCAL);

	setenv("TAM_RING_CURL", "/nonexistent/curl", 1);
	CHECK(ring_http_post_form("https://a.example.invalid/t", fields, 1, 5,
	                          &status, &body, &len, err, sizeof err)
	      == RING_HTTP_LOCAL);
	CHECK(strstr(err, "cannot run") != NULL);
}

int main(void)
{
	const char *tmp = getenv("TMPDIR");
	if (!tmp || tmp[0] != '/')
		tmp = "/tmp";
	snprintf(dir, sizeof dir, "%s/tam-ring-http.XXXXXX", tmp);
	if (!mkdtemp(dir)) {
		perror("mkdtemp");
		return 1;
	}
	snprintf(log_path, sizeof log_path, "%s/config", dir);
	snprintf(body_path, sizeof body_path, "%s/body", dir);
	setenv("FAKE_CURL_LOG", log_path, 1);
	setenv("FAKE_CURL_BODY", body_path, 1);
	char *cwd = getcwd(NULL, 0);
	char fake[4096];
	snprintf(fake, sizeof fake, "%s/tests/fake-curl", cwd ? cwd : ".");
	free(cwd);
	setenv("TAM_RING_CURL", fake, 1);

	test_ok();
	test_statuses();
	test_refusals();

	unlink(log_path);
	unlink(body_path);
	rmdir(dir);
	return finish("test_http");
}
