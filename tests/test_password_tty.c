/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring password on a real (pseudo) terminal.
 *
 *   test_password_tty <tam-ring> <config>
 *
 * The config has a password account named "mail". The caller sets HOME,
 * XDG_STATE_HOME and PATH, so nothing of the user's is touched. The test
 * never waits for time to pass: it types once the question is on the
 * screen.
 */
#include "check.h"

#include <errno.h>
#include <poll.h>
#include <pty.h>
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>
#include <utmp.h>

#define FAIL_AFTER_MS 30000     /* only a broken run gets here */

static const char *ring, *config;

struct session {
	int master, slave;          /* slave stays open to read its modes */
	pid_t pid;
	char seen[8192];
	size_t len, from;           /* the next search starts at from */
};

static bool start(struct session *s, const char *command)
{
	memset(s, 0, sizeof *s);
	if (openpty(&s->master, &s->slave, NULL, NULL, NULL) < 0)
		return false;
	s->pid = fork();
	if (s->pid < 0)
		return false;
	if (s->pid == 0) {
		close(s->master);
		if (login_tty(s->slave) < 0)
			_exit(126);
		execl(ring, "tam-ring", "-c", config, command, "mail",
		      (char *)NULL);
		_exit(127);
	}
	return true;
}

static bool more(struct session *s)
{
	struct pollfd p = { .fd = s->master, .events = POLLIN };
	int r;
	do
		r = poll(&p, 1, FAIL_AFTER_MS);
	while (r < 0 && errno == EINTR);
	if (r <= 0 || s->len + 1 >= sizeof s->seen)
		return false;
	ssize_t n = read(s->master, s->seen + s->len,
	                 sizeof s->seen - 1 - s->len);
	if (n <= 0)
		return false;
	s->len += (size_t)n;
	s->seen[s->len] = '\0';
	return true;
}

static bool wait_for(struct session *s, const char *text)
{
	for (;;) {
		char *at = strstr(s->seen + s->from, text);
		if (at) {
			s->from = (size_t)(at - s->seen) + strlen(text);
			return true;
		}
		if (!more(s)) {
			fprintf(stderr, "never saw '%s'\n", text);
			kill(s->pid, SIGKILL);
			return false;
		}
	}
}

static void type(struct session *s, const char *text)
{
	CHECK(write(s->master, text, strlen(text)) == (ssize_t)strlen(text));
}

static bool echo_on(const struct session *s)
{
	struct termios t;
	CHECK(tcgetattr(s->slave, &t) == 0);
	return (t.c_lflag & ECHO) && (t.c_lflag & ICANON);
}

/* Wait for the program, then read the rest of what it wrote. */
static int finish_session(struct session *s)
{
	int status = -1;
	while (waitpid(s->pid, &status, 0) < 0 && errno == EINTR)
		;
	struct pollfd p = { .fd = s->master, .events = POLLIN };
	while (poll(&p, 1, 0) > 0 && more(s))
		;
	CHECK(echo_on(s));
	close(s->master);
	close(s->slave);
	return status;
}

static bool exited(int status, int code)
{
	if (WIFEXITED(status) && WEXITSTATUS(status) == code)
		return true;
	fprintf(stderr, "wait status %#x, want exit %d\n", (unsigned)status,
	        code);
	return false;
}

/* What tam-ring access prints now. */
static void stored_is(const char *want)
{
	struct session s;
	CHECK(start(&s, "access"));
	CHECK(exited(finish_session(&s), 0));
	size_t n = strlen(want);
	CHECK(s.len >= n + 1 && strncmp(s.seen, want, n) == 0 &&
	      (s.seen[n] == '\r' || s.seen[n] == '\n'));
}

/* Type two answers; none of it may show. */
static void answer(const char *first, const char *second, int code,
                   const char *message)
{
	struct session s;
	CHECK(start(&s, "password"));
	if (wait_for(&s, "App password for mail: ")) {
		CHECK(!echo_on(&s));
		type(&s, first);
		type(&s, "\r");
		if (second && wait_for(&s, "The same again: ")) {
			CHECK(!echo_on(&s));
			type(&s, second);
			type(&s, "\r");
		}
	}
	CHECK(exited(finish_session(&s), code));
	CHECK(strstr(s.seen, message) != NULL);
	CHECK(strstr(s.seen, "TTYPASS") == NULL);
}

static void stopped_by(const char *key, int sig)
{
	struct session s;
	CHECK(start(&s, "password"));
	if (wait_for(&s, "App password for mail: ")) {
		type(&s, "TTYPASS-partial");
		type(&s, key);
	}
	int status = finish_session(&s);
	CHECK(WIFSIGNALED(status) && WTERMSIG(status) == sig);
	CHECK(!WCOREDUMP(status));
	CHECK(strstr(s.seen, "TTYPASS") == NULL);
}

int main(int argc, char **argv)
{
	if (argc != 3)
		return 2;
	ring = argv[1];
	config = argv[2];

	/* Stored exactly as typed, spaces included. */
	answer("TTYPASS one two ", "TTYPASS one two ", 0, "password stored");
	stored_is("TTYPASS one two ");

	/* Backspace (over one UTF-8 character too) and Ctrl+U. */
	answer("wrong\025TTYPASS-\303\251\177x", "TTYPASS-xy\177", 0,
	       "password stored");
	stored_is("TTYPASS-x");

	/* A paste with both lines at once. */
	answer("TTYPASS-2\nTTYPASS-2", NULL, 0, "password stored");
	stored_is("TTYPASS-2");

	/* Each refusal keeps the stored password. */
	answer("TTYPASS-3", "TTYPASS-4", 1, "the two passwords differ");
	answer("", NULL, 1, "the password is empty");
	answer("TTYPASS\033[A", NULL, 1, "control character");
	answer("TTYPASS\004", NULL, 1, "cancelled");
	stopped_by("\003", SIGINT);
	stopped_by("\034", SIGQUIT);

	/* Ctrl+Z does nothing: a stopped prompt would leave echo off. */
	answer("TTY\032PASS-5", "TTYPASS-5", 0, "password stored");
	stored_is("TTYPASS-5");
	return finish("test_password_tty");
}
