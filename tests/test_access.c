/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for access and renew.
 */
#include "check.h"
#include "access.h"
#include "crypt.h"
#include "record.h"
#include "store.h"

#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <tam.h>

static char tmpdir[256];
static char bin_dir[300];
static char state_dir[300];
static char gpg_path[300];
static char curl_path[300];
static char body_path[300];

static void write_script(const char *path, const char *text)
{
	CHECK(tam_fs_write_atomic(path, text, strlen(text), 0, 0755) == 0);
}

static void set_body(const char *text)
{
	CHECK(tam_fs_write_atomic(body_path, text, strlen(text), 0, 0600) == 0);
}

static void make_config(struct ring_config *cfg,
                        struct ring_account *account)
{
	memset(cfg, 0, sizeof *cfg);
	ring_config_init(cfg);
	cfg->backend = RING_BACKEND_GPG;
	cfg->gpg_recipient = strdup("test@example.invalid");
	cfg->refresh_before_expiry = 90;
	cfg->n_accounts = 1;
	cfg->accounts = calloc(1, sizeof *cfg->accounts);
	memset(account, 0, sizeof *account);
	account->name = strdup("work");
	account->token_uri = strdup("https://auth.example.invalid/token");
	account->client_id = strdup("id-123");
	account->client_secret = strdup("client-secret");
	account->refresh_before_expiry = -1;
	cfg->accounts[0] = *account;
}

static void write_token(long expires_in)
{
	struct ring_crypt crypt;
	ring_crypt_gpg(&crypt, gpg_path, "test@example.invalid");
	struct ring_store store;
	char err[200] = "";
	CHECK(ring_store_open(&store, state_dir, &crypt, err, sizeof err) == 0);
	struct ring_token token;
	memset(&token, 0, sizeof token);
	token.access_token = strdup("OLD-ACCESS");
	token.refresh_token = strdup("OLD-REFRESH");
	token.token_type = strdup("Bearer");
	token.expires_at = (long long)time(NULL) + expires_in;
	token.obtained_at = (long long)time(NULL);
	int write_rc = ring_store_write(&store, "work", &token, err, sizeof err);
	if (write_rc != 0)
		fprintf(stderr, "test_access setup write: %s\n", err);
	CHECK(write_rc == 0);
	ring_token_free(&token);
	ring_store_close(&store);
}

static void read_access(char *out, size_t outlen)
{
	struct ring_store store;
	struct ring_crypt crypt;
	ring_crypt_gpg(&crypt, gpg_path, "test@example.invalid");
	char err[200] = "";
	CHECK(ring_store_open(&store, state_dir, &crypt, err, sizeof err) == 0);
	struct ring_token token;
	memset(&token, 0, sizeof token);
	bool found = false;
	CHECK(ring_store_read(&store, "work", &token, &found,
	                      err, sizeof err) == 0);
	CHECK(found);
	strncpy(out, token.access_token, outlen - 1);
	out[outlen - 1] = '\0';
	ring_token_free(&token);
	ring_store_close(&store);
}

static FILE *capture_stream(char *data, size_t size)
{
	return fmemopen(data, size, "w");
}

int main(void)
{
	CHECK(snprintf(tmpdir, sizeof tmpdir, "/tmp/tam-ring-access-XXXXXX") <
	      (int)sizeof tmpdir);
	char *made = mkdtemp(tmpdir);
	CHECK(made != NULL);
	snprintf(bin_dir, sizeof bin_dir, "%s/bin", tmpdir);
	snprintf(state_dir, sizeof state_dir, "%s/tamlinux/tam-ring",
	         tmpdir);
	snprintf(gpg_path, sizeof gpg_path, "%s/bin/gpg", tmpdir);
	snprintf(curl_path, sizeof curl_path, "%s/bin/curl", tmpdir);
	snprintf(body_path, sizeof body_path, "%s/body", tmpdir);
	CHECK(tam_fs_mkdir_p(bin_dir, 0755) == true);
	snprintf(state_dir, sizeof state_dir, "%s/tamlinux", tmpdir);
	CHECK(tam_fs_mkdir_p(state_dir, 0700) == true);
	snprintf(state_dir, sizeof state_dir, "%s/tamlinux/tam-ring",
	         tmpdir);
	CHECK(tam_fs_mkdir_p(state_dir, 0700) == true);

	write_script(gpg_path,
	             "#!/bin/sh\n"
	             "/bin/cat\n");
	write_script(curl_path,
	             "#!/bin/sh\n"
	             "/bin/cat >/dev/null\n"
	             "[ -n \"${FAKE_CURL_BODY:-}\" ] && /bin/cat \"$FAKE_CURL_BODY\"\n"
	             "printf '\\n%s' \"${FAKE_CURL_STATUS:-200}\"\n");
	setenv("PATH", bin_dir, 1);
	setenv("TAM_RING_CURL", curl_path, 1);
	setenv("XDG_STATE_HOME", tmpdir, 1);

	struct ring_config cfg;
	struct ring_account account;
	make_config(&cfg, &account);

	write_token(3600);
	char stdout_buf[256] = "";
	char stderr_buf[512] = "";
	FILE *out = capture_stream(stdout_buf, sizeof stdout_buf);
	FILE *errs = capture_stream(stderr_buf, sizeof stderr_buf);
	setenv("FAKE_CURL_BODY", body_path, 1);
	set_body("{\"access_token\":\"NO-CALL\",\"refresh_token\":\"NO-CALL\","
	         "\"token_type\":\"Bearer\",\"expires_in\":3600}");
	CHECK(ring_access(&cfg, &cfg.accounts[0], false,
	                  out, errs) == 0);
	fclose(out);
	fclose(errs);
	CHECK(strcmp(stdout_buf, "OLD-ACCESS\n") == 0);

	write_token(30);
	set_body("{\"access_token\":\"EARLY-ACCESS\",\"token_type\":\"Bearer\","
	         "\"expires_in\":3600}");
	setenv("FAKE_CURL_STATUS", "200", 1);
	out = capture_stream(stdout_buf, sizeof stdout_buf);
	errs = capture_stream(stderr_buf, sizeof stderr_buf);
	CHECK(ring_access(&cfg, &cfg.accounts[0], false, out, errs) == 0);
	fclose(out);
	fclose(errs);
	CHECK(strcmp(stdout_buf, "EARLY-ACCESS\n") == 0);

	set_body("{\"access_token\":\"NEW-ACCESS\",\"token_type\":\"Bearer\","
	         "\"expires_in\":3600}");
	setenv("FAKE_CURL_STATUS", "200", 1);
	out = capture_stream(stdout_buf, sizeof stdout_buf);
	errs = capture_stream(stderr_buf, sizeof stderr_buf);
	CHECK(ring_access(&cfg, &cfg.accounts[0], true, out, errs) == 0);
	fclose(out);
	fclose(errs);
	CHECK(strcmp(stdout_buf, "NEW-ACCESS\n") == 0);
	char stored[256];
	read_access(stored, sizeof stored);
	CHECK(strcmp(stored, "NEW-ACCESS") == 0);

	set_body("{\"error\":\"temporarily_unavailable\"}");
	setenv("FAKE_CURL_STATUS", "503", 1);
	out = capture_stream(stdout_buf, sizeof stdout_buf);
	errs = capture_stream(stderr_buf, sizeof stderr_buf);
	CHECK(ring_access(&cfg, &cfg.accounts[0], true,
	                  out, errs) == RING_EXIT_TRANSIENT);
	fclose(out);
	fclose(errs);
	CHECK(strstr(stderr_buf, "transient HTTP 503") != NULL);

	set_body("{\"error\":\"invalid_grant\"}");
	setenv("FAKE_CURL_STATUS", "400", 1);
	out = capture_stream(stdout_buf, sizeof stdout_buf);
	errs = capture_stream(stderr_buf, sizeof stderr_buf);
	CHECK(ring_access(&cfg, &cfg.accounts[0], true,
	                  out, errs) == RING_EXIT_NEEDS_LOGIN);
	fclose(out);
	fclose(errs);
	CHECK(strstr(stderr_buf, "invalid_grant") != NULL);

	ring_config_free(&cfg);
	unlink(body_path);
	unlink(curl_path);
	unlink(gpg_path);
	rmdir(bin_dir);
	char file[400];
	snprintf(file, sizeof file, "%s/work.state", state_dir);
	unlink(file);
	snprintf(file, sizeof file, "%s/work.lock", state_dir);
	unlink(file);
	rmdir(state_dir);
	char parent[300];
	snprintf(parent, sizeof parent, "%s/tamlinux", tmpdir);
	rmdir(parent);
	rmdir(tmpdir);
	return finish("test_access");
}
