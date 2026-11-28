/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the token store.
 */
#include "store.h"
#include "secret.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <unistd.h>

static int set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static int set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (err && errlen) {
		va_list ap;
		va_start(ap, fmt);
		vsnprintf(err, errlen, fmt, ap);
		va_end(ap);
	}
	return -1;
}

/* <dir>/<account><suffix>. Account names are checked by the config
 * (letters, digits, @ . _ + -; never starting with "."), so the name is
 * one safe path component; check again here all the same. */
static char *account_path(const char *dir, const char *account,
                          const char *suffix)
{
	if (!*account || account[0] == '.' || strchr(account, '/')) {
		errno = EINVAL;
		return NULL;
	}
	size_t n = strlen(dir) + strlen(account) + strlen(suffix) + 2;
	char *p = malloc(n);
	if (p)
		snprintf(p, n, "%s/%s%s", dir, account, suffix);
	return p;
}

int ring_store_open(struct ring_store *s, const char *dir,
                    const struct ring_crypt *crypt, char *err, size_t errlen)
{
	s->dir = NULL;
	s->crypt = crypt;
	if (!tam_fs_mkdir_p(dir, 0700))
		return set_err(err, errlen, "%s: cannot create: %s", dir,
		               strerror(errno));
	struct stat st;
	if (stat(dir, &st) < 0 || !S_ISDIR(st.st_mode))
		return set_err(err, errlen, "%s: not a directory", dir);
	if (st.st_uid != geteuid())
		return set_err(err, errlen, "%s: owned by another user", dir);
	if (st.st_mode & (S_IRWXG | S_IRWXO))
		return set_err(err, errlen, "%s: group or others have access; "
		               "run chmod 700 on it", dir);
	s->dir = strdup(dir);
	if (!s->dir)
		return set_err(err, errlen, "out of memory");
	return 0;
}

void ring_store_close(struct ring_store *s)
{
	free(s->dir);
	s->dir = NULL;
}

int ring_store_lock(const struct ring_store *s, const char *account,
                    int timeout_ms, char *err, size_t errlen)
{
	char *path = account_path(s->dir, account, ".lock");
	if (!path)
		return set_err(err, errlen, "bad account name");
	int fd = tam_fs_lock(path, timeout_ms);
	if (fd < 0) {
		int e = errno;
		if (e == EWOULDBLOCK)
			set_err(err, errlen, "%s is busy: another tam-ring held it "
			        "for %d seconds", account, timeout_ms / 1000);
		else
			set_err(err, errlen, "%s: %s", path, strerror(e));
		free(path);
		errno = e;
		return -1;
	}
	free(path);
	return fd;
}

void ring_store_unlock(int fd)
{
	if (fd >= 0)
		tam_fs_unlock(fd);
}

bool ring_store_has(const char *dir, const char *account)
{
	char *path = account_path(dir, account, ".state");
	bool has = path && access(path, F_OK) == 0;
	free(path);
	return has;
}

int ring_store_read(const struct ring_store *s, const char *account,
                    struct ring_token *t, bool *found, char *err,
                    size_t errlen)
{
	memset(t, 0, sizeof *t);
	*found = false;
	char *path = account_path(s->dir, account, ".state");
	if (!path)
		return set_err(err, errlen, "bad account name");
	size_t len = 0;
	char *cipher = tam_fs_read(path, RING_STATE_MAX, &len);
	if (!cipher) {
		int e = errno;
		free(path);
		if (e == ENOENT)
			return 0;
		return set_err(err, errlen, "%s.state: %s", account, strerror(e));
	}
	free(path);

	char *plain = NULL;
	size_t plain_len = 0;
	int rc = s->crypt->decrypt(s->crypt, cipher, len, &plain, &plain_len,
	                           err, errlen);
	free(cipher);
	if (rc < 0)
		return -1;
	char why[160];
	rc = ring_token_parse(plain, plain_len, t, why, sizeof why);
	ring_wipe(plain, plain_len);
	free(plain);
	if (rc < 0)
		return set_err(err, errlen, "%s.state: %s", account, why);
	*found = true;
	return 0;
}

int ring_store_write(const struct ring_store *s, const char *account,
                     const struct ring_token *t, char *err, size_t errlen)
{
	char *path = account_path(s->dir, account, ".state");
	if (!path)
		return set_err(err, errlen, "bad account name");
	char *plain = NULL;
	size_t plain_len = 0;
	if (ring_token_format(t, &plain, &plain_len, err, errlen) < 0) {
		free(path);
		return -1;
	}
	char *cipher = NULL;
	size_t cipher_len = 0;
	int rc = s->crypt->encrypt(s->crypt, plain, plain_len, &cipher,
	                           &cipher_len, err, errlen);
	ring_wipe(plain, plain_len);
	free(plain);
	if (rc < 0) {
		free(path);
		return -1;
	}
	if (cipher_len == 0) {
		free(cipher);
		free(path);
		return set_err(err, errlen, "encryption gave no output");
	}
	int w = tam_fs_write_atomic(path, cipher, cipher_len,
	                            TAM_FS_REPLACE_LINK, 0600);
	int e = errno;
	free(cipher);
	free(path);
	if (w < 0)
		return set_err(err, errlen, "%s.state: %s", account, strerror(e));
	if (w > 0)
		return set_err(err, errlen, "%s.state: written, but the "
		               "directory could not be synced: %s", account,
		               strerror(e));
	return 0;
}
