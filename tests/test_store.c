/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the token store: directory checks, an encrypted round
 * trip, file modes, and the lock across processes.
 *
 * A test cipher (XOR with a "TEST" header) stands in for gpg, so these
 * run anywhere; tests/test_gpg.c covers gpg itself.
 */
#include "check.h"
#include "store.h"
#include "secret.h"

#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <tam.h>
#include <time.h>
#include <unistd.h>

static int xor_copy(const char *in, size_t len, char **out, size_t *out_len)
{
	char *b = malloc(len + 1);
	if (!b)
		return -1;
	for (size_t i = 0; i < len; i++)
		b[i] = (char)(in[i] ^ 0x5a);
	b[len] = '\0';
	*out = b;
	*out_len = len;
	return 0;
}

static int test_encrypt(const struct ring_crypt *c, const char *in,
                        size_t len, char **out, size_t *out_len, char *err,
                        size_t errlen)
{
	(void)c, (void)err, (void)errlen;
	char *x;
	size_t n;
	if (xor_copy(in, len, &x, &n) < 0)
		return -1;
	char *b = malloc(n + 5);
	if (!b) {
		free(x);
		return -1;
	}
	memcpy(b, "TEST", 4);
	memcpy(b + 4, x, n);
	b[n + 4] = '\0';
	free(x);
	*out = b;
	*out_len = n + 4;
	return 0;
}

static int test_decrypt(const struct ring_crypt *c, const char *in,
                        size_t len, char **out, size_t *out_len, char *err,
                        size_t errlen)
{
	(void)c;
	if (len < 4 || memcmp(in, "TEST", 4) != 0) {
		snprintf(err, errlen, "not a test cipher text");
		return -1;
	}
	return xor_copy(in + 4, len - 4, out, out_len);
}

static const struct ring_crypt test_crypt = {
	test_encrypt, test_decrypt, "test", "nobody"
};

static char base[256];

static bool contains(const char *hay, size_t n, const char *needle)
{
	size_t m = strlen(needle);
	for (size_t i = 0; i + m <= n; i++)
		if (memcmp(hay + i, needle, m) == 0)
			return true;
	return false;
}

static char *path_in(const char *leaf)
{
	size_t n = strlen(base) + strlen(leaf) + 2;
	char *p = malloc(n);
	snprintf(p, n, "%s/%s", base, leaf);
	return p;
}

static void test_open(void)
{
	struct ring_store s;
	char err[200] = "";
	char *dir = path_in("state/tamlinux/tam-ring");
	CHECK(ring_store_open(&s, dir, &test_crypt, err, sizeof err) == 0);
	struct stat st;
	CHECK(stat(dir, &st) == 0 && (st.st_mode & 0777) == 0700);
	ring_store_close(&s);

	chmod(dir, 0755);
	CHECK(ring_store_open(&s, dir, &test_crypt, err, sizeof err) < 0);
	CHECK(strstr(err, "chmod 700") != NULL);
	ring_store_close(&s);
	chmod(dir, 0700);
	free(dir);
}

static void test_round_trip(void)
{
	struct ring_store s;
	char err[200] = "";
	char *dir = path_in("rt");
	CHECK(ring_store_open(&s, dir, &test_crypt, err, sizeof err) == 0);

	struct ring_token t;
	bool found = true;
	CHECK(ring_store_read(&s, "work", &t, &found, err, sizeof err) == 0);
	CHECK(!found);
	CHECK(!ring_store_has(dir, "work"));
	ring_token_free(&t);

	struct ring_token w = {
		.access_token = "PLAIN-ACCESS", .refresh_token = "PLAIN-REFRESH",
		.token_type = "Bearer", .expires_at = 2000, .obtained_at = 1000,
	};
	CHECK(ring_store_write(&s, "work", &w, err, sizeof err) == 0);
	CHECK(ring_store_has(dir, "work"));

	/* On disk: mode 0600, and no plain text. */
	char *state = path_in("rt/work.state");
	struct stat st;
	CHECK(stat(state, &st) == 0 && (st.st_mode & 0777) == 0600);
	size_t len = 0;
	char *raw = tam_fs_read(state, 0, &len);
	CHECK(raw && memcmp(raw, "TEST", 4) == 0);
	CHECK(raw && !contains(raw, len, "PLAIN"));
	free(raw);

	CHECK(ring_store_read(&s, "work", &t, &found, err, sizeof err) == 0);
	CHECK(found);
	CHECK(t.access_token && strcmp(t.access_token, "PLAIN-ACCESS") == 0);
	CHECK(t.refresh_token && strcmp(t.refresh_token, "PLAIN-REFRESH") == 0);
	CHECK(t.expires_at == 2000);
	ring_token_free(&t);

	/* A damaged file is an error, not "no record". */
	CHECK(tam_fs_write_atomic(state, "garbage", 7, 0, 0600) == 0);
	CHECK(ring_store_read(&s, "work", &t, &found, err, sizeof err) < 0);
	CHECK(strstr(err, "not a test cipher") != NULL);
	ring_token_free(&t);

	CHECK(ring_store_lock(&s, "../x", 0, err, sizeof err) < 0);
	CHECK(ring_store_lock(&s, ".hidden", 0, err, sizeof err) < 0);
	free(state);
	free(dir);
	ring_store_close(&s);
}

static void sleep_ms(long ms)
{
	struct timespec ts = { ms / 1000, (ms % 1000) * 1000000L };
	while (nanosleep(&ts, &ts) < 0 && errno == EINTR)
		;
}

/* One child holds the lock; the parent must time out, then get it. */
static void test_lock_timeout(void)
{
	struct ring_store s;
	char err[200] = "";
	char *dir = path_in("lock");
	CHECK(ring_store_open(&s, dir, &test_crypt, err, sizeof err) == 0);
	int ready[2];
	CHECK(pipe(ready) == 0);
	pid_t pid = fork();
	if (pid == 0) {
		int fd = ring_store_lock(&s, "acct", 1000, err, sizeof err);
		char c = fd >= 0 ? 'y' : 'n';
		if (write(ready[1], &c, 1) != 1)
			_exit(2);
		sleep_ms(400);
		ring_store_unlock(fd);
		_exit(fd >= 0 ? 0 : 1);
	}
	char c = 0;
	CHECK(read(ready[0], &c, 1) == 1 && c == 'y');
	int fd = ring_store_lock(&s, "acct", 50, err, sizeof err);
	CHECK(fd < 0 && errno == EWOULDBLOCK);
	CHECK(strstr(err, "busy") != NULL);
	fd = ring_store_lock(&s, "acct", 3000, err, sizeof err);
	CHECK(fd >= 0);
	ring_store_unlock(fd);
	int status = 0;
	waitpid(pid, &status, 0);
	CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	close(ready[0]);
	close(ready[1]);
	free(dir);
	ring_store_close(&s);
}

/* Several processes each read the record, wait, and write it back with
 * a counter plus one, all under the lock. Without the lock (or with a
 * lock on the replaced state file) updates are lost. */
static void test_lock_serializes(void)
{
	struct ring_store s;
	char err[200] = "";
	char *dir = path_in("serial");
	CHECK(ring_store_open(&s, dir, &test_crypt, err, sizeof err) == 0);
	struct ring_token zero = {
		.access_token = "0", .token_type = "Bearer",
		.expires_at = 1, .obtained_at = 1,
	};
	CHECK(ring_store_write(&s, "acct", &zero, err, sizeof err) == 0);

	enum { N = 5 };
	pid_t pids[N];
	for (int i = 0; i < N; i++) {
		pids[i] = fork();
		if (pids[i] != 0)
			continue;
		int fd = ring_store_lock(&s, "acct", 10000, err, sizeof err);
		if (fd < 0)
			_exit(1);
		struct ring_token t;
		bool found;
		if (ring_store_read(&s, "acct", &t, &found, err, sizeof err) < 0 ||
		    !found)
			_exit(2);
		long n = strtol(t.access_token, NULL, 10);
		sleep_ms(30);
		char next[24];
		snprintf(next, sizeof next, "%ld", n + 1);
		struct ring_token u = {
			.access_token = next, .token_type = "Bearer",
			.expires_at = 1, .obtained_at = 1,
		};
		int rc = ring_store_write(&s, "acct", &u, err, sizeof err);
		ring_token_free(&t);
		ring_store_unlock(fd);
		_exit(rc == 0 ? 0 : 3);
	}
	for (int i = 0; i < N; i++) {
		int status = 0;
		waitpid(pids[i], &status, 0);
		CHECK(WIFEXITED(status) && WEXITSTATUS(status) == 0);
	}
	struct ring_token t;
	bool found = false;
	CHECK(ring_store_read(&s, "acct", &t, &found, err, sizeof err) == 0);
	CHECK(found && t.access_token && strcmp(t.access_token, "5") == 0);
	ring_token_free(&t);
	free(dir);
	ring_store_close(&s);
}

int main(void)
{
	const char *tmp = getenv("TMPDIR");
	if (!tmp || tmp[0] != '/')
		tmp = "/tmp";
	snprintf(base, sizeof base, "%s/tam-ring-store.XXXXXX", tmp);
	if (!mkdtemp(base)) {
		perror("mkdtemp");
		return 1;
	}
	test_open();
	test_round_trip();
	test_lock_timeout();
	test_lock_serializes();
	char *slash = strrchr(base, '/');
	*slash = '\0';
	int dirfd = open(base[0] ? base : "/", O_RDONLY | O_DIRECTORY);
	if (dirfd >= 0) {
		tam_fs_remove_tree(dirfd, slash + 1);
		close(dirfd);
	}
	return finish("test_store");
}
