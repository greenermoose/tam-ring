/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The gpg backend against real gpg, with a throwaway key in a temporary
 * GNUPGHOME, so the user's own keys are never touched. Skipped when gpg
 * is not installed.
 */
#include "check.h"
#include "crypt.h"
#include "secret.h"
#include "store.h"

#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <unistd.h>

#define UID "tam-ring test <test@tam-ring.invalid>"
#define RECIPIENT "test@tam-ring.invalid"

static char home[256];

static int run(const char *const argv[])
{
	tam_exec_result_t r = tam_exec(argv, 60000);
	int rc = r.exit_code;
	if (rc != 0 && r.stderr_buf)
		fprintf(stderr, "%s: %s", argv[0], r.stderr_buf);
	tam_exec_result_free(&r);
	return rc;
}

static void test_round_trip(void)
{
	struct ring_crypt c;
	ring_crypt_gpg(&c, NULL, RECIPIENT);
	const char *plain = "tam-ring-state=1\naccess_token=GPG-PLAIN\n";
	char *cipher = NULL, *back = NULL;
	size_t clen = 0, blen = 0;
	char err[300] = "";
	CHECK(c.encrypt(&c, plain, strlen(plain), &cipher, &clen, err,
	                sizeof err) == 0);
	if (err[0])
		fprintf(stderr, "encrypt: %s\n", err);
	CHECK(cipher && clen > 0);
	bool leaked = false;
	for (size_t i = 0; cipher && i + 9 <= clen; i++)
		if (memcmp(cipher + i, "GPG-PLAIN", 9) == 0)
			leaked = true;
	CHECK(!leaked);
	CHECK(c.decrypt(&c, cipher, clen, &back, &blen, err, sizeof err) == 0);
	CHECK(back && blen == strlen(plain) && memcmp(back, plain, blen) == 0);
	if (back) {
		ring_wipe(back, blen);
		free(back);
	}
	free(cipher);

	CHECK(c.decrypt(&c, "not gpg", 7, &back, &blen, err, sizeof err) < 0);
	CHECK(strstr(err, "gpg failed") != NULL);

	struct ring_crypt nobody;
	ring_crypt_gpg(&nobody, NULL, "nobody@tam-ring.invalid");
	CHECK(nobody.encrypt(&nobody, plain, strlen(plain), &cipher, &clen,
	                     err, sizeof err) < 0);
}

static void test_store_with_gpg(void)
{
	struct ring_crypt c;
	ring_crypt_gpg(&c, NULL, RECIPIENT);
	char dir[300];
	snprintf(dir, sizeof dir, "%s/state", home);
	struct ring_store s;
	char err[300] = "";
	CHECK(ring_store_open(&s, dir, &c, err, sizeof err) == 0);
	struct ring_token w = {
		.access_token = "acc", .refresh_token = "ref",
		.token_type = "Bearer", .expires_at = 9, .obtained_at = 8,
	};
	int fd = ring_store_lock(&s, "work", 1000, err, sizeof err);
	CHECK(fd >= 0);
	CHECK(ring_store_write(&s, "work", &w, err, sizeof err) == 0);
	struct ring_token t;
	bool found = false;
	CHECK(ring_store_read(&s, "work", &t, &found, err, sizeof err) == 0);
	CHECK(found && t.refresh_token && strcmp(t.refresh_token, "ref") == 0);
	ring_token_free(&t);
	/* An app password: back as it was, and nowhere in the file. */
	struct ring_token p = { .password = "made-up pass word",
	                        .obtained_at = 8 };
	CHECK(ring_store_write(&s, "work", &p, err, sizeof err) == 0);
	CHECK(ring_store_read(&s, "work", &t, &found, err, sizeof err) == 0);
	CHECK(found && t.password && !t.access_token &&
	      strcmp(t.password, "made-up pass word") == 0);
	ring_token_free(&t);
	char path[400];
	snprintf(path, sizeof path, "%s/work.state", dir);
	size_t n = 0;
	char *cipher = tam_fs_read(path, RING_STATE_MAX, &n);
	CHECK(cipher && n > 0);
	for (size_t i = 0; cipher && i + 7 <= n; i++)
		CHECK(memcmp(cipher + i, "made-up", 7) != 0);
	free(cipher);
	ring_store_unlock(fd);
	ring_store_close(&s);
}

static void test_from_config(void)
{
	struct ring_config cfg;
	ring_config_init(&cfg);
	struct ring_crypt c;
	char err[300] = "";
	CHECK(ring_crypt_from_config(&cfg, &c, err, sizeof err) < 0);
	CHECK(strstr(err, "gpg_recipient") != NULL);
	cfg.backend = RING_BACKEND_SECRET_TOOL;
	CHECK(ring_crypt_from_config(&cfg, &c, err, sizeof err) < 0);
	CHECK(strstr(err, "0.5.0") != NULL);
	ring_config_free(&cfg);
}

int main(void)
{
	test_from_config();
	char *gpg = tam_which("gpg");
	if (!gpg) {
		printf("test_gpg: SKIPPED, gpg is not installed\n");
		return finish("test_gpg");
	}
	free(gpg);

	const char *tmp = getenv("TMPDIR");
	if (!tmp || tmp[0] != '/')
		tmp = "/tmp";
	snprintf(home, sizeof home, "%s/tam-ring-gpg.XXXXXX", tmp);
	if (!mkdtemp(home)) {
		perror("mkdtemp");
		return 1;
	}
	setenv("GNUPGHOME", home, 1);
	const char *const gen[] = {
		"gpg", "--batch", "--quiet", "--pinentry-mode", "loopback",
		"--passphrase", "", "--quick-gen-key", UID, NULL
	};
	CHECK(run(gen) == 0);

	test_round_trip();
	test_store_with_gpg();

	const char *const kill[] = { "gpgconf", "--kill", "gpg-agent", NULL };
	run(kill);
	char *slash = strrchr(home, '/');
	*slash = '\0';
	int dirfd = open(home[0] ? home : "/", O_RDONLY | O_DIRECTORY);
	if (dirfd >= 0) {
		tam_fs_remove_tree(dirfd, slash + 1);
		close(dirfd);
	}
	return finish("test_gpg");
}
