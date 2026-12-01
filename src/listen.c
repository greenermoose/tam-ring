/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the one-shot callback listener (plans/P03, 0.3.1).
 *
 * POSIX sockets and poll(); nothing else is added. The socket is bound
 * to a loopback address only, because a redirect_uri names loopback
 * and an ssh -L tunnel arrives there too.
 */
#include "listen.h"
#include "pkce.h"
#include "secret.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <netinet/in.h>
#include <poll.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <tam.h>
#include <unistd.h>

/* A handle_conn result that is not an enum value: keep waiting. */
#define LISTEN_CONTINUE 100

static const char page_ok[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>tam-ring is signed in. You can close this window.</p>\n"
	"</body></html>\n";
static const char page_denied[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>tam-ring could not sign in. You can close this window.</p>\n"
	"</body></html>\n";
static const char page_mismatch[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>This sign-in link is not valid for this session.</p>\n"
	"</body></html>\n";
static const char page_bad[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>tam-ring could not read this request.</p>\n"
	"</body></html>\n";
static const char page_notfound[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>Not found.</p>\n"
	"</body></html>\n";
static const char page_method[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>tam-ring answers GET only here.</p>\n"
	"</body></html>\n";
static const char page_toobig[] =
	"<!DOCTYPE html>\n<html><head><title>tam-ring</title></head><body>\n"
	"<p>tam-ring could not read this request.</p>\n"
	"</body></html>\n";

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

struct ring_addr {
	struct sockaddr_storage ss;
	socklen_t len;
};

static unsigned addr_port(const struct ring_addr *a)
{
	if (a->ss.ss_family == AF_INET)
		return ntohs(((const struct sockaddr_in *)&a->ss)->sin_port);
	return ntohs(((const struct sockaddr_in6 *)&a->ss)->sin6_port);
}

/* Read "port" (0 to 65535) at s, up to the first '/' or the end. */
static int take_port(const char *s, unsigned *port, const char **rest,
                     char *err, size_t errlen)
{
	unsigned long v = 0;
	const char *p = s;
	if (*p < '0' || *p > '9')
		return set_err(err, errlen, "listen: no port after ':'");
	while (*p >= '0' && *p <= '9') {
		v = v * 10 + (unsigned long)(*p - '0');
		if (v > 65535)
			return set_err(err, errlen, "listen: port above 65535");
		p++;
	}
	*port = (unsigned)v;
	*rest = p;
	return 0;
}

/* "host:port" or "[address]:port"; loopback only. */
static int parse_listen_addr(const char *s, struct ring_addr *a, char *err,
                             size_t errlen)
{
	if (!s || *s == '\0')
		return set_err(err, errlen, "listen: no address");

	char host[64];
	const char *port_at;
	if (s[0] == '[') {
		const char *close = strchr(s, ']');
		if (!close || close == s + 1 || close[1] != ':')
			return set_err(err, errlen,
			               "listen: want [address]:port");
		size_t n = (size_t)(close - s - 1);
		if (n >= sizeof host)
			return set_err(err, errlen, "listen: address too long");
		memcpy(host, s + 1, n);
		host[n] = '\0';
		port_at = close + 1;
	} else {
		const char *colon = strrchr(s, ':');
		if (!colon || colon == s)
			return set_err(err, errlen, "listen: want host:port");
		size_t n = (size_t)(colon - s);
		if (n >= sizeof host)
			return set_err(err, errlen, "listen: address too long");
		memcpy(host, s, n);
		host[n] = '\0';
		port_at = colon;
	}

	unsigned port;
	const char *rest;
	if (take_port(port_at + 1, &port, &rest, err, errlen) < 0)
		return -1;
	if (*rest != '\0')
		return set_err(err, errlen, "listen: want host:port");

	memset(a, 0, sizeof *a);
	struct in6_addr v6;
	if (strcmp(host, "127.0.0.1") == 0 || strcmp(host, "localhost") == 0) {
		struct sockaddr_in *v4 = (struct sockaddr_in *)&a->ss;
		v4->sin_family = AF_INET;
		v4->sin_port = htons((unsigned short)port);
		v4->sin_addr.s_addr = htonl(INADDR_LOOPBACK);
		a->len = sizeof *v4;
		return 0;
	}
	if (inet_pton(AF_INET6, host, &v6) == 1 &&
	    IN6_IS_ADDR_LOOPBACK(&v6)) {
		struct sockaddr_in6 *a6 = (struct sockaddr_in6 *)&a->ss;
		a6->sin6_family = AF_INET6;
		a6->sin6_port = htons((unsigned short)port);
		a6->sin6_addr = v6;
		a->len = sizeof *a6;
		return 0;
	}
	return set_err(err, errlen,
	               "listen: only a loopback address is bound "
	               "(127.0.0.1, localhost or [::1])");
}

/* The path and, when given, the port of the redirect_uri. */
struct ring_redirect {
	bool has_port;
	unsigned port;
	char path[256];
};

static int parse_redirect_uri(const char *uri, struct ring_redirect *r,
                              char *err, size_t errlen)
{
	r->has_port = false;
	r->port = 0;
	strcpy(r->path, "/");
	if (!uri || *uri == '\0')
		return 0;

	const char *rest;
	if (strncmp(uri, "http://localhost", 16) == 0)
		rest = uri + 16;
	else if (strncmp(uri, "http://127.0.0.1", 16) == 0)
		rest = uri + 16;
	else
		return set_err(err, errlen, "redirect_uri: want "
		               "http://localhost or http://127.0.0.1");

	if (*rest == ':') {
		unsigned port;
		const char *p;
		if (take_port(rest + 1, &port, &p, err, errlen) < 0)
			return -1;
		if (port == 0)
			return set_err(err, errlen, "redirect_uri: port 0");
		r->has_port = true;
		r->port = port;
		rest = p;
	}
	if (*rest == '\0')
		return 0;
	if (*rest != '/')
		return set_err(err, errlen, "redirect_uri: bad path");
	if (strlen(rest) >= sizeof r->path)
		return set_err(err, errlen, "redirect_uri: path too long");
	strcpy(r->path, rest);
	return 0;
}

static void address_string(const struct sockaddr_storage *ss, char *out,
                           size_t outlen)
{
	char host[INET6_ADDRSTRLEN];
	if (ss->ss_family == AF_INET) {
		const struct sockaddr_in *v4 = (const struct sockaddr_in *)ss;
		if (inet_ntop(AF_INET, &v4->sin_addr, host, sizeof host))
			snprintf(out, outlen, "%s:%u", host,
			         ntohs(v4->sin_port));
	} else {
		const struct sockaddr_in6 *v6 = (const struct sockaddr_in6 *)ss;
		if (inet_ntop(AF_INET6, &v6->sin6_addr, host, sizeof host))
			snprintf(out, outlen, "[%s]:%u", host,
			         ntohs(v6->sin6_port));
	}
}

int ring_listen_open(struct ring_listen *l, const char *http_listen,
                     const char *redirect_uri, char *err, size_t errlen)
{
	if (!l)
		return set_err(err, errlen, "listen: no struct");
	l->fd = -1;
	l->address[0] = '\0';
	l->path[0] = '\0';

	struct ring_redirect rd;
	if (parse_redirect_uri(redirect_uri, &rd, err, errlen) < 0)
		return -1;
	snprintf(l->path, sizeof l->path, "%s", rd.path);

	struct ring_addr addr;
	if (http_listen && *http_listen) {
		if (parse_listen_addr(http_listen, &addr, err, errlen) < 0)
			return -1;
		if (rd.has_port && addr_port(&addr) != rd.port)
			return set_err(err, errlen, "listen: http_listen and "
			               "redirect_uri name different ports");
	} else {
		char spec[32];
		snprintf(spec, sizeof spec, "127.0.0.1:%u",
		         rd.has_port ? rd.port : 0);
		if (parse_listen_addr(spec, &addr, err, errlen) < 0)
			return -1;
	}

	int fd = socket(addr.ss.ss_family, SOCK_STREAM | SOCK_CLOEXEC, 0);
	if (fd < 0)
		return set_err(err, errlen, "listen: no socket: %s",
		               strerror(errno));
	int one = 1;
	(void)setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
	if (bind(fd, (const struct sockaddr *)&addr.ss, addr.len) < 0) {
		int e = errno;
		close(fd);
		return set_err(err, errlen, "listen: cannot bind port %u: %s",
		               addr_port(&addr), strerror(e));
	}
	if (listen(fd, 8) < 0) {
		int e = errno;
		close(fd);
		return set_err(err, errlen, "listen: cannot listen: %s",
		               strerror(e));
	}

	struct sockaddr_storage got;
	socklen_t gotlen = sizeof got;
	if (getsockname(fd, (struct sockaddr *)&got, &gotlen) < 0) {
		int e = errno;
		close(fd);
		return set_err(err, errlen, "listen: cannot read the port: %s",
		               strerror(e));
	}
	address_string(&got, l->address, sizeof l->address);
	if (l->address[0] == '\0') {
		close(fd);
		return set_err(err, errlen, "listen: cannot read the address");
	}
	l->fd = fd;
	return 0;
}

void ring_listen_close(struct ring_listen *l)
{
	if (!l || l->fd < 0)
		return;
	close(l->fd);
	l->fd = -1;
}

static int ms_left(int64_t deadline)
{
	int64_t left = deadline - tam_monotonic_ms();
	if (left <= 0)
		return 0;
	if (left > INT_MAX)
		return INT_MAX;
	return (int)left;
}

static void send_all(int fd, const char *p, size_t n)
{
	while (n > 0) {
		ssize_t w = send(fd, p, n, MSG_NOSIGNAL);
		if (w < 0) {
			if (errno == EINTR)
				continue;
			return;
		}
		p += (size_t)w;
		n -= (size_t)w;
	}
}

static void reply(int fd, int status, const char *reason, const char *body)
{
	char head[256];
	int n = snprintf(head, sizeof head,
	                 "HTTP/1.1 %d %s\r\n"
	                 "Content-Type: text/html; charset=utf-8\r\n"
	                 "Content-Length: %zu\r\n"
	                 "Cache-Control: no-store\r\n"
	                 "Connection: close\r\n\r\n",
	                 status, reason, strlen(body));
	if (n > 0)
		send_all(fd, head, (size_t)n);
	send_all(fd, body, strlen(body));
}

static int hexval(int c)
{
	if (c >= '0' && c <= '9')
		return c - '0';
	if (c >= 'a' && c <= 'f')
		return c - 'a' + 10;
	if (c >= 'A' && c <= 'F')
		return c - 'A' + 10;
	return -1;
}

/* A query value, percent-decoded, into a new string. */
static int url_decode(const char *s, size_t len, char **out, char *err,
                      size_t errlen)
{
	char *b = malloc(len + 1);
	if (!b)
		return set_err(err, errlen, "listen: no memory");
	size_t j = 0;
	size_t i;
	for (i = 0; i < len; i++) {
		unsigned char c = (unsigned char)s[i];
		if (c == '+') {
			b[j++] = ' ';
			continue;
		}
		if (c == '%') {
			if (i + 2 >= len) {
				free(b);
				return set_err(err, errlen,
				               "listen: short escape in query");
			}
			int hi = hexval((unsigned char)s[i + 1]);
			int lo = hexval((unsigned char)s[i + 2]);
			if (hi < 0 || lo < 0) {
				free(b);
				return set_err(err, errlen,
				               "listen: bad escape in query");
			}
			c = (unsigned char)(hi * 16 + lo);
			if (c == '\0') {
				free(b);
				return set_err(err, errlen,
				               "listen: NUL in a query value");
			}
			b[j++] = (char)c;
			i += 2;
			continue;
		}
		b[j++] = (char)c;
	}
	b[j] = '\0';
	*out = b;
	return 0;
}

struct qparams {
	char *code;
	char *error;
	char *description;
	char *state;
};

static void qparams_free(struct qparams *q)
{
	ring_secret_free(q->code);
	ring_secret_free(q->error);
	ring_secret_free(q->description);
	ring_secret_free(q->state);
	q->code = q->error = q->description = q->state = NULL;
}

/* The four callback keys, each at most once; others are ignored. */
static int parse_query(const char *query, struct qparams *q, char *err,
                       size_t errlen)
{
	memset(q, 0, sizeof *q);
	const char *p = query;
	while (*p) {
		const char *end = strchr(p, '&');
		if (!end)
			end = p + strlen(p);
		const char *eq = memchr(p, '=', (size_t)(end - p));
		const char *key = p;
		size_t keylen = (size_t)((eq ? eq : end) - p);
		const char *val = eq ? eq + 1 : end;
		size_t vallen = (size_t)(end - val);

		char **slot = NULL;
		if (keylen == 5 && memcmp(key, "state", 5) == 0)
			slot = &q->state;
		else if (keylen == 4 && memcmp(key, "code", 4) == 0)
			slot = &q->code;
		else if (keylen == 5 && memcmp(key, "error", 5) == 0)
			slot = &q->error;
		else if (keylen == 17 &&
		         memcmp(key, "error_description", 17) == 0)
			slot = &q->description;

		if (slot) {
			if (*slot) {
				qparams_free(q);
				return set_err(err, errlen,
				               "listen: a query key is given "
				               "twice");
			}
			if (url_decode(val, vallen, slot, err, errlen) < 0) {
				qparams_free(q);
				return -1;
			}
		}
		p = (*end != '\0') ? end + 1 : end;
	}
	return 0;
}

/* Answer one connection. LISTEN_CONTINUE keeps the wait going; a
 * RING_LISTEN_* value ends it; -1 is tam-ring's own failure. */
static int handle_conn(struct ring_listen *l, int cfd, const char *expected,
                       int64_t deadline, struct ring_callback *cb,
                       char *err, size_t errlen)
{
	char req[RING_LISTEN_MAX_REQ + 1];
	size_t len = 0;
	req[0] = '\0';

	for (;;) {
		if (strstr(req, "\r\n\r\n"))
			break;
		int left = ms_left(deadline);
		if (left <= 0)
			return LISTEN_CONTINUE;
		struct pollfd pfd = { .fd = cfd, .events = POLLIN };
		int pr = poll(&pfd, 1, left);
		if (pr < 0) {
			if (errno == EINTR)
				continue;
			return set_err(err, errlen, "listen: poll: %s",
			               strerror(errno));
		}
		if (pr == 0)
			return LISTEN_CONTINUE;
		if (len >= RING_LISTEN_MAX_REQ) {
			reply(cfd, 431, "Request Header Fields Too Large",
			      page_toobig);
			return LISTEN_CONTINUE;
		}
		ssize_t n = read(cfd, req + len, RING_LISTEN_MAX_REQ - len);
		if (n < 0) {
			if (errno == EINTR)
				continue;
			return LISTEN_CONTINUE;   /* the client went away */
		}
		if (n == 0)
			return LISTEN_CONTINUE;
		len += (size_t)n;
		req[len] = '\0';
		if (len == RING_LISTEN_MAX_REQ && !strstr(req, "\r\n\r\n")) {
			reply(cfd, 431, "Request Header Fields Too Large",
			      page_toobig);
			return LISTEN_CONTINUE;
		}
	}

	char *nl = strstr(req, "\r\n");
	if (nl)
		*nl = '\0';
	char *sp = strchr(req, ' ');
	if (!sp) {
		reply(cfd, 400, "Bad Request", page_bad);
		return LISTEN_CONTINUE;
	}
	*sp = '\0';
	char *target = sp + 1;
	char *sp2 = strchr(target, ' ');
	if (!sp2) {
		reply(cfd, 400, "Bad Request", page_bad);
		return LISTEN_CONTINUE;
	}
	*sp2 = '\0';

	if (strcmp(req, "GET") != 0) {
		reply(cfd, 405, "Method Not Allowed", page_method);
		return LISTEN_CONTINUE;
	}
	if (target[0] != '/') {
		reply(cfd, 400, "Bad Request", page_bad);
		return LISTEN_CONTINUE;
	}

	const char *query = "";
	char *qmark = strchr(target, '?');
	if (qmark) {
		*qmark = '\0';
		query = qmark + 1;
	}
	if (strcmp(target, l->path) != 0) {
		reply(cfd, 404, "Not Found", page_notfound);
		return LISTEN_CONTINUE;
	}

	struct qparams q;
	if (parse_query(query, &q, err, errlen) < 0) {
		reply(cfd, 400, "Bad Request", page_bad);
		return LISTEN_CONTINUE;
	}
	if (!q.state || !ring_state_matches(expected, q.state)) {
		qparams_free(&q);
		reply(cfd, 400, "Bad Request", page_mismatch);
		return RING_LISTEN_STATE_MISMATCH;
	}
	if (q.error) {
		cb->error = q.error;
		q.error = NULL;
		cb->error_description = q.description;
		q.description = NULL;
		qparams_free(&q);
		reply(cfd, 200, "OK", page_denied);
		return RING_LISTEN_OAUTH_ERROR;
	}
	if (!q.code) {
		qparams_free(&q);
		reply(cfd, 400, "Bad Request", page_bad);
		return LISTEN_CONTINUE;
	}
	cb->code = q.code;
	q.code = NULL;
	qparams_free(&q);
	reply(cfd, 200, "OK", page_ok);
	return RING_LISTEN_OK;
}

enum ring_listen_result ring_listen_wait(struct ring_listen *l,
                                         const char *expected_state,
                                         int timeout_ms,
                                         struct ring_callback *cb,
                                         char *err, size_t errlen)
{
	if (!cb) {
		set_err(err, errlen, "listen: no callback struct");
		ring_listen_close(l);
		return RING_LISTEN_FAIL;
	}
	memset(cb, 0, sizeof *cb);
	if (!l || l->fd < 0) {
		set_err(err, errlen, "listen: not open");
		return RING_LISTEN_FAIL;
	}
	if (!expected_state || *expected_state == '\0') {
		set_err(err, errlen, "listen: no state to compare");
		ring_listen_close(l);
		return RING_LISTEN_FAIL;
	}
	if (timeout_ms < 0)
		timeout_ms = 0;
	int64_t deadline = tam_monotonic_ms() + timeout_ms;

	for (;;) {
		int left = ms_left(deadline);
		if (left <= 0) {
			ring_listen_close(l);
			return RING_LISTEN_TIMEOUT;
		}
		struct pollfd pfd = { .fd = l->fd, .events = POLLIN };
		int pr = poll(&pfd, 1, left);
		if (pr < 0) {
			if (errno == EINTR)
				continue;
			set_err(err, errlen, "listen: poll: %s",
			        strerror(errno));
			ring_listen_close(l);
			return RING_LISTEN_FAIL;
		}
		if (pr == 0) {
			ring_listen_close(l);
			return RING_LISTEN_TIMEOUT;
		}

		int cfd = accept(l->fd, NULL, NULL);
		if (cfd < 0) {
			if (errno == EINTR || errno == ECONNABORTED)
				continue;
			set_err(err, errlen, "listen: accept: %s",
			        strerror(errno));
			ring_listen_close(l);
			return RING_LISTEN_FAIL;
		}
		(void)fcntl(cfd, F_SETFD, FD_CLOEXEC);
		int r = handle_conn(l, cfd, expected_state, deadline, cb, err,
		                    errlen);
		close(cfd);
		if (r == LISTEN_CONTINUE)
			continue;
		ring_listen_close(l);
		if (r < 0)
			return RING_LISTEN_FAIL;
		return (enum ring_listen_result)r;
	}
}

void ring_callback_free(struct ring_callback *cb)
{
	if (!cb)
		return;
	ring_secret_free(cb->code);
	ring_secret_free(cb->error);
	ring_secret_free(cb->error_description);
	cb->code = cb->error = cb->error_description = NULL;
}
