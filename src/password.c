/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: reading and storing an app password.
 *
 * The password comes from the terminal or from stdin, never from argv or
 * the environment. It is kept in buffers of a fixed size, so no growing
 * buffer leaves a copy behind, and each one is wiped.
 */
#include "password.h"
#include "access.h"
#include "crypt.h"
#include "record.h"
#include "secret.h"
#include "store.h"

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/prctl.h>
#include <termios.h>
#include <time.h>
#include <tam.h>
#include <tam_tty.h>
#include <unistd.h>

/* One byte over the limit, so a longer password is refused, not cut. */
#define LINE_CAP (RING_PASSWORD_MAX + 2)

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

static int refuse(const char *why, char *err, size_t errlen)
{
	return set_err(err, errlen, "the password %s; nothing was stored", why);
}

int ring_password_read_line(int fd, char **out, char *err, size_t errlen)
{
	*out = NULL;
	/* Room for "\r" too, which is dropped from the end. */
	size_t cap = LINE_CAP + 1, n = 0;
	char *buf = malloc(cap);
	if (!buf)
		return set_err(err, errlen, "out of memory");
	int rc = 0;
	/* One byte at a time, so nothing after the line is taken. */
	while (n + 1 < cap) {
		char c;
		ssize_t r = read(fd, &c, 1);
		if (r < 0 && errno == EINTR)
			continue;
		if (r < 0)
			rc = set_err(err, errlen, "cannot read the password: %s",
			             strerror(errno));
		if (r <= 0 || c == '\n')
			break;
		if (c == '\0') {
			rc = refuse("contains a control character", err, errlen);
			break;
		}
		buf[n++] = c;
	}
	if (rc == 0) {
		if (n > 0 && buf[n - 1] == '\r')
			n--;
		buf[n] = '\0';
		const char *why = ring_password_check(buf);
		if (why)
			rc = refuse(why, err, errlen);
	}
	if (rc < 0) {
		ring_wipe(buf, cap);
		free(buf);
		return -1;
	}
	*out = buf;
	return 0;
}

/* The terminal, and what was typed past the end of a line (a paste may
 * hold both lines). */
struct prompt {
	tam_tty_t tty;
	char ahead[256];
	size_t pos, len;
};

/* Turn echo off, and check that it is. Ctrl+Z is turned off too: stopping
 * here would hand the shell a terminal without echo, and the key throws
 * away what was typed. Dying or tam_tty_close undoes all of it. */
static bool hide_typing(tam_tty_t *tty)
{
	struct termios tio;
	if (tam_tty_install_restore(tty) < 0 ||
	    tam_tty_cbreak(tty, true) < 0 ||
	    tcgetattr(tty->in_fd, &tio) < 0)
		return false;
	tio.c_cc[VSUSP] = _POSIX_VDISABLE;
	/* Discards what was typed before now: it was shown. */
	return tcsetattr(tty->in_fd, TCSAFLUSH, &tio) == 0 &&
	       tcgetattr(tty->in_fd, &tio) == 0 &&
	       !(tio.c_lflag & (ECHO | ECHONL));
}

/* Drop the last character: its UTF-8 continuation bytes, then the first. */
static size_t erase_last(char *buf, size_t n)
{
	while (n > 0) {
		unsigned char c = (unsigned char)buf[--n];
		buf[n] = '\0';
		if ((c & 0xc0) != 0x80)
			break;
	}
	return n;
}

/* Ask once. buf has LINE_CAP bytes. */
static int ask(struct prompt *p, const char *question, char *buf, char *err,
               size_t errlen)
{
	size_t n = 0;
	bool done = false;
	if (tam_tty_write(&p->tty, question, strlen(question)) < 0)
		return set_err(err, errlen, "cannot write to the terminal");
	while (!done) {
		if (p->pos == p->len) {
			int r = tam_tty_read(&p->tty, p->ahead, sizeof p->ahead, -1);
			if (r == 0)
				continue;
			if (r < 0)
				return set_err(err, errlen, "the terminal closed; "
				               "nothing was stored");
			p->pos = 0;
			p->len = (size_t)r;
		}
		char c = p->ahead[p->pos];
		p->ahead[p->pos++] = '\0';
		if (c == '\n' || c == '\r') {
			done = true;
		} else if (c == 0x7f || c == '\b') {
			n = erase_last(buf, n);
		} else if (c == 0x15) {             /* Ctrl+U clears the line */
			ring_wipe(buf, LINE_CAP);
			n = 0;
		} else if (c == 0x1a) {             /* Ctrl+Z does nothing */
			continue;
		} else if (c == 0x04) {             /* Ctrl+D gives up */
			tam_tty_write(&p->tty, "\n", 1);
			return set_err(err, errlen, "cancelled; nothing was stored");
		} else if (n + 1 < LINE_CAP) {
			/* A NUL would end the text early: keep it refusable. */
			buf[n++] = c ? c : 0x01;
		}
	}
	buf[n] = '\0';
	tam_tty_write(&p->tty, "\n", 1);
	const char *why = ring_password_check(buf);
	return why ? refuse(why, err, errlen) : 0;
}

/* Ask twice on the controlling terminal. *out is a new secret. */
static int ask_twice(const char *account, char **out, char *err,
                     size_t errlen)
{
	*out = NULL;
	/* /dev/tty, so the question is seen and echo is off even when stdout
	 * or stderr goes to a file. */
	int fd = open("/dev/tty", O_RDWR | O_CLOEXEC | O_NOCTTY);
	if (fd < 0)
		return set_err(err, errlen, "cannot open the terminal: %s",
		               strerror(errno));
	struct prompt p;
	memset(&p, 0, sizeof p);
	char *first = calloc(1, LINE_CAP);
	char *second = calloc(1, LINE_CAP);
	int rc = 0;

	bool opened = tam_tty_open(&p.tty, fd, fd) == 0;
	if (!first || !second)
		rc = set_err(err, errlen, "out of memory");
	else if (!opened || !hide_typing(&p.tty))
		rc = set_err(err, errlen, "cannot turn off echo on the terminal; "
		             "nothing was read");
	if (rc == 0) {
		char question[RING_NAME_MAX + 32];
		snprintf(question, sizeof question, "App password for %s: ",
		         account);
		rc = ask(&p, question, first, err, errlen);
	}
	if (rc == 0)
		rc = ask(&p, "The same again: ", second, err, errlen);
	if (rc == 0 && strcmp(first, second) != 0)
		rc = set_err(err, errlen, "the two passwords differ; nothing "
		             "was stored");
	if (opened)
		tam_tty_close(&p.tty);
	close(fd);
	ring_wipe(&p, sizeof p);
	if (second)
		ring_wipe(second, LINE_CAP);
	free(second);
	if (rc < 0) {
		if (first)
			ring_wipe(first, LINE_CAP);
		free(first);
		return -1;
	}
	*out = first;
	return 0;
}

static int store_password(const struct ring_store *store,
                          const char *account, char *password, char *err,
                          size_t errlen)
{
	struct ring_token token;
	memset(&token, 0, sizeof token);
	token.password = password;
	token.obtained_at = (long long)time(NULL);
	int lock_fd = ring_store_lock(store, account, RING_LOCK_TIMEOUT_MS,
	                              err, errlen);
	if (lock_fd < 0)
		return -1;
	int rc = ring_store_write(store, account, &token, err, errlen);
	ring_store_unlock(lock_fd);
	return rc;
}

int ring_password(const struct ring_config *cfg,
                  const struct ring_account *a, int in_fd, FILE *errs)
{
	char err[512] = "";
	if (a->kind != RING_KIND_PASSWORD) {
		fprintf(errs, "tam-ring: account '%s' signs in with OAuth2; use "
		        "tam-ring authorize, or set kind = password\n", a->name);
		return RING_EXIT_USAGE;
	}
	/* Find a broken setup before asking for anything. */
	struct ring_crypt crypt;
	struct ring_store store;
	char *state_dir = tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL, false);
	if (!state_dir) {
		fprintf(errs, "tam-ring: cannot find state directory\n");
		return RING_EXIT_TRANSIENT;
	}
	if (ring_crypt_from_config(cfg, &crypt, err, sizeof err) < 0 ||
	    ring_store_open(&store, state_dir, &crypt, err, sizeof err) < 0) {
		fprintf(errs, "tam-ring: %s\n", err);
		free(state_dir);
		return RING_EXIT_TRANSIENT;
	}
	free(state_dir);

	/* A crash or Ctrl+\ must not leave the password in a core dump. */
	int dumpable = prctl(PR_GET_DUMPABLE, 0, 0, 0, 0);
	prctl(PR_SET_DUMPABLE, 0, 0, 0, 0);
	char *password = NULL;
	int rc = isatty(in_fd)
	             ? ask_twice(a->name, &password, err, sizeof err)
	             : ring_password_read_line(in_fd, &password, err, sizeof err);
	if (rc == 0)
		rc = store_password(&store, a->name, password, err, sizeof err);
	ring_secret_free(password);
	if (dumpable == 1)
		prctl(PR_SET_DUMPABLE, 1, 0, 0, 0);
	ring_store_close(&store);
	if (rc < 0) {
		fprintf(errs, "tam-ring: %s\n", err);
		return RING_EXIT_TRANSIENT;
	}
	fprintf(errs, "tam-ring: password stored for account '%s'\n", a->name);
	return 0;
}
