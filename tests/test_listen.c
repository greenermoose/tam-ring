/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * Unit tests for the one-shot callback listener, on the loopback
 * interface: binding, the deadline, an unrelated request, the state
 * check, a provider error, and a held port.
 */
#include "check.h"
#include "listen.h"
#include "pkce.h"

#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <tam.h>
#include <unistd.h>

static int connect_to(const struct ring_listen *l)
{
	char addr[64];
	snprintf(addr, sizeof addr, "%s", l->address);
	char *colon = strrchr(addr, ':');
	if (!colon)
		return -1;
	*colon = '\0';

	struct sockaddr_in sa;
	memset(&sa, 0, sizeof sa);
	sa.sin_family = AF_INET;
	sa.sin_port = htons((unsigned short)atoi(colon + 1));
	if (inet_pton(AF_INET, addr, &sa.sin_addr) != 1)
		return -1;

	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	if (connect(fd, (struct sockaddr *)&sa, sizeof sa) < 0) {
		close(fd);
		return -1;
	}
	return fd;
}

static void send_str(int fd, const char *s)
{
	size_t n = strlen(s);
	while (n > 0) {
		ssize_t w = send(fd, s, n, MSG_NOSIGNAL);
		if (w < 0) {
			if (errno == EINTR)
				continue;
			return;
		}
		s += (size_t)w;
		n -= (size_t)w;
	}
}

static void read_reply(int fd, char *buf, size_t cap)
{
	size_t len = 0;
	while (len + 1 < cap) {
		ssize_t n = read(fd, buf + len, cap - 1 - len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			break;
		}
		if (n == 0)
			break;
		len += (size_t)n;
	}
	buf[len] = '\0';
}

/* "GET <path>?<extra>state=<state> ..." */
static void send_callback(int fd, const char *path, const char *state,
                          const char *extra)
{
	char line[512];
	snprintf(line, sizeof line,
	         "GET %s?%sstate=%s HTTP/1.1\r\nHost: 127.0.0.1\r\n\r\n",
	         path, extra, state);
	send_str(fd, line);
}

static void make_state(char *buf, size_t n)
{
	char err[128] = "";
	CHECK(ring_state_make(buf, n, err, sizeof err) == 0);
}

static int free_port(void)
{
	int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return -1;
	struct sockaddr_in sa;
	memset(&sa, 0, sizeof sa);
	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sa.sin_port = 0;
	if (bind(fd, (struct sockaddr *)&sa, sizeof sa) < 0) {
		close(fd);
		return -1;
	}
	socklen_t len = sizeof sa;
	if (getsockname(fd, (struct sockaddr *)&sa, &len) < 0) {
		close(fd);
		return -1;
	}
	int port = ntohs(sa.sin_port);
	close(fd);
	return port;
}

static void test_callback(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, "http://127.0.0.1/cb", err,
	                       sizeof err) == 0);
	CHECK(strncmp(l.address, "127.0.0.1:", 10) == 0);
	CHECK(strcmp(l.path, "/cb") == 0);

	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/cb", state,
	              "code=4%2F0A%2Bx%20y%26z&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_OK);
	if (r != RING_LISTEN_OK)
		fprintf(stderr, "callback: %s\n", err);
	CHECK(cb.code && strcmp(cb.code, "4/0A+x y&z") == 0);

	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 200 ") != NULL);
	CHECK(strstr(resp, "close this window") != NULL);

	ring_callback_free(&cb);
	close(fd);
	ring_listen_close(&l);
}

static void test_timeout(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, NULL, err, sizeof err) == 0);
	CHECK(strcmp(l.path, "/") == 0);

	struct ring_callback cb;
	int64_t t0 = tam_monotonic_ms();
	enum ring_listen_result r = ring_listen_wait(&l, state, 150, &cb,
	                                             err, sizeof err);
	int64_t dt = tam_monotonic_ms() - t0;
	CHECK(r == RING_LISTEN_TIMEOUT);
	CHECK(dt >= 140);
	CHECK(dt < 5000);

	/* The socket is closed on return: no second wait. */
	CHECK(ring_listen_wait(&l, state, 50, &cb, err, sizeof err) ==
	      RING_LISTEN_FAIL);
	ring_callback_free(&cb);
	ring_listen_close(&l);
}

static void test_unrelated_then_callback(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, "http://localhost/cb", err,
	                       sizeof err) == 0);

	int favicon = connect_to(&l);
	CHECK(favicon >= 0);
	send_str(favicon, "GET /favicon.ico HTTP/1.1\r\nHost: x\r\n\r\n");

	int cb_fd = connect_to(&l);
	CHECK(cb_fd >= 0);
	send_callback(cb_fd, "/cb", state, "code=abc&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_OK);
	CHECK(cb.code && strcmp(cb.code, "abc") == 0);

	char resp[2048];
	read_reply(favicon, resp, sizeof resp);
	CHECK(strstr(resp, " 404 ") != NULL);
	read_reply(cb_fd, resp, sizeof resp);
	CHECK(strstr(resp, " 200 ") != NULL);

	ring_callback_free(&cb);
	close(favicon);
	close(cb_fd);
	ring_listen_close(&l);
}

static void test_state_mismatch(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, "http://127.0.0.1/cb", err,
	                       sizeof err) == 0);

	/* The same request with one state character changed. */
	char wrong[RING_PKCE_LEN + 1];
	memcpy(wrong, state, sizeof wrong);
	wrong[0] = (state[0] == 'A') ? 'B' : 'A';

	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/cb", wrong, "code=abc&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_STATE_MISMATCH);
	CHECK(cb.code == NULL);

	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 400 ") != NULL);
	CHECK(strstr(resp, "not valid for this session") != NULL);
	CHECK(ring_listen_wait(&l, state, 50, &cb, err, sizeof err) ==
	      RING_LISTEN_FAIL);

	ring_callback_free(&cb);
	close(fd);
	ring_listen_close(&l);
}

static void test_oauth_error(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, "http://127.0.0.1/cb", err,
	                       sizeof err) == 0);
	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/cb", state,
	              "error=access_denied&error_description=The+user+denied&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_OAUTH_ERROR);
	CHECK(cb.error && strcmp(cb.error, "access_denied") == 0);
	CHECK(cb.error_description &&
	      strcmp(cb.error_description, "The user denied") == 0);

	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 200 ") != NULL);
	CHECK(strstr(resp, "could not sign in") != NULL);

	ring_callback_free(&cb);
	close(fd);
	ring_listen_close(&l);
}

static void test_bad_request_keeps_waiting(void)
{
	struct ring_listen l;
	char err[200] = "";
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);

	CHECK(ring_listen_open(&l, NULL, "http://127.0.0.1/cb", err,
	                       sizeof err) == 0);
	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/cb", state, "code=%ZZ&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 300, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_TIMEOUT);

	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 400 ") != NULL);
	close(fd);
	ring_listen_close(&l);
}

static void test_fixed_port(void)
{
	int port = free_port();
	CHECK(port > 0);
	if (port <= 0)
		return;

	struct ring_listen l;
	char err[200] = "";
	char spec[32];
	char uri[64];
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);
	snprintf(spec, sizeof spec, "127.0.0.1:%d", port);
	snprintf(uri, sizeof uri, "http://127.0.0.1:%d/cb", port);

	CHECK(ring_listen_open(&l, spec, uri, err, sizeof err) == 0);
	CHECK(strcmp(l.address, spec) == 0);

	/* The port cannot be taken while the listener holds it. */
	int other = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
	CHECK(other >= 0);
	struct sockaddr_in sa;
	memset(&sa, 0, sizeof sa);
	sa.sin_family = AF_INET;
	sa.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	sa.sin_port = htons((unsigned short)port);
	CHECK(bind(other, (struct sockaddr *)&sa, sizeof sa) < 0);
	CHECK(errno == EADDRINUSE);
	close(other);

	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/cb", state, "code=abc&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_OK);
	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 200 ") != NULL);

	ring_callback_free(&cb);
	close(fd);
	ring_listen_close(&l);
}

static void test_redirect_port(void)
{
	int port = free_port();
	CHECK(port > 0);
	if (port <= 0)
		return;

	struct ring_listen l;
	char err[200] = "";
	char uri[64];
	char state[RING_PKCE_LEN + 1];
	make_state(state, sizeof state);
	snprintf(uri, sizeof uri, "http://localhost:%d/done", port);

	CHECK(ring_listen_open(&l, NULL, uri, err, sizeof err) == 0);
	char want[32];
	snprintf(want, sizeof want, "127.0.0.1:%d", port);
	CHECK(strcmp(l.address, want) == 0);
	CHECK(strcmp(l.path, "/done") == 0);

	int fd = connect_to(&l);
	CHECK(fd >= 0);
	send_callback(fd, "/done", state, "code=abc&");

	struct ring_callback cb;
	enum ring_listen_result r = ring_listen_wait(&l, state, 2000, &cb,
	                                             err, sizeof err);
	CHECK(r == RING_LISTEN_OK);
	char resp[2048];
	read_reply(fd, resp, sizeof resp);
	CHECK(strstr(resp, " 200 ") != NULL);

	ring_callback_free(&cb);
	close(fd);
	ring_listen_close(&l);
}

static void test_refusals(void)
{
	struct ring_listen l;
	char err[200] = "";

	CHECK(ring_listen_open(NULL, NULL, NULL, err, sizeof err) < 0);

	err[0] = '\0';
	CHECK(ring_listen_open(&l, "10.0.0.1:8080", NULL, err,
	                       sizeof err) < 0);
	CHECK(strstr(err, "loopback") != NULL);

	CHECK(ring_listen_open(&l, "nonsense", NULL, err, sizeof err) < 0);
	CHECK(ring_listen_open(&l, NULL, "http://example.com/", err,
	                       sizeof err) < 0);
	CHECK(ring_listen_open(&l, NULL, "http://127.0.0.1:0/cb", err,
	                       sizeof err) < 0);

	err[0] = '\0';
	CHECK(ring_listen_open(&l, "127.0.0.1:12345",
	                       "http://127.0.0.1:12346/cb", err,
	                       sizeof err) < 0);
	CHECK(strstr(err, "different ports") != NULL);

	/* No address and no redirect_uri: 127.0.0.1 on any port, path "/". */
	CHECK(ring_listen_open(&l, NULL, NULL, err, sizeof err) == 0);
	CHECK(strcmp(l.path, "/") == 0);
	ring_listen_close(&l);

	struct ring_callback cb;
	CHECK(ring_listen_wait(NULL, "state", 10, &cb, err, sizeof err) ==
	      RING_LISTEN_FAIL);

	CHECK(ring_listen_open(&l, NULL, NULL, err, sizeof err) == 0);
	CHECK(ring_listen_wait(&l, "state", 10, NULL, err, sizeof err) ==
	      RING_LISTEN_FAIL);

	CHECK(ring_listen_open(&l, NULL, NULL, err, sizeof err) == 0);
	CHECK(ring_listen_wait(&l, "", 10, &cb, err, sizeof err) ==
	      RING_LISTEN_FAIL);
	ring_listen_close(&l);
}

static void test_ipv6(void)
{
	struct ring_listen l;
	char err[200] = "";
	if (ring_listen_open(&l, "[::1]:0", NULL, err, sizeof err) < 0)
		return;   /* no IPv6 on this host */
	CHECK(strncmp(l.address, "[::1]:", 6) == 0);
	ring_listen_close(&l);
}

int main(void)
{
	test_callback();
	test_timeout();
	test_unrelated_then_callback();
	test_state_mismatch();
	test_oauth_error();
	test_bad_request_keeps_waiting();
	test_fixed_port();
	test_redirect_port();
	test_refusals();
	test_ipv6();
	return finish("test_listen");
}
