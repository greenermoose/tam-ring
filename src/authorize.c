/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the browser authorization URL and command (plans/P03, 0.3.2).
 *
 * A URL is built in one buffer of exactly its final size, so no growing
 * buffer leaves copies of a value behind. Only unreserved characters go
 * through unchanged. The client_secret is never part of a URL.
 */
#include "authorize.h"
#include "listen.h"
#include "pkce.h"
#include "secret.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>

#define RING_REDIRECT_MAX (64 + 256 + 8)  /* "http://" + address + path */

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

static void report(FILE *fp, const char *fmt, ...) TAM_PRINTF(2, 3);

static void report(FILE *fp, const char *fmt, ...)
{
	if (!fp)
		return;
	va_list ap;
	va_start(ap, fmt);
	fputs("tam-ring: ", fp);
	vfprintf(fp, fmt, ap);
	fputc('\n', fp);
	va_end(ap);
}

/* Provider text comes back from a callback: keep it on one line. */
static void print_safe(FILE *fp, const char *s, size_t max)
{
	if (!fp || !s)
		return;
	size_t n = strlen(s);
	for (size_t i = 0; i < n && i < max; i++) {
		unsigned char c = (unsigned char)s[i];
		fputc(c >= 0x20 && c <= 0x7e ? (int)c : '?', fp);
	}
	if (n > max)
		fputs("...", fp);
}

const struct ring_account *ring_find_account(const struct ring_config *cfg,
                                              const char *name)
{
	if (!cfg || !name)
		return NULL;
	for (size_t i = 0; i < cfg->n_accounts; i++)
		if (strcmp(cfg->accounts[i].name, name) == 0)
			return &cfg->accounts[i];
	return NULL;
}

static bool unreserved(unsigned char c)
{
	return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '.' ||
	       c == '_' || c == '~';
}

static size_t encoded_len(const char *s)
{
	size_t n = 0;
	for (const unsigned char *p = (const unsigned char *)s; *p; p++)
		n += unreserved(*p) ? 1 : 3;
	return n;
}

static char *encode_into(char *dst, const char *s)
{
	static const char hex[] = "0123456789ABCDEF";
	for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
		if (unreserved(*p)) {
			*dst++ = (char)*p;
		} else {
			*dst++ = '%';
			*dst++ = hex[*p >> 4];
			*dst++ = hex[*p & 15];
		}
	}
	return dst;
}

static bool add_size(size_t *n, size_t v)
{
	if (v > SIZE_MAX - *n)
		return false;
	*n += v;
	return true;
}

static void put_str(char **cursor, const char *s)
{
	size_t n = strlen(s);
	memcpy(*cursor, s, n);
	*cursor += n;
}

int ring_auth_url(const struct ring_account *a, const struct ring_pkce *p,
                  const char *state, const char *bound_address,
                  const char *callback_path, bool no_hint,
                  char **url, size_t *url_len, char *err, size_t errlen)
{
	if (url)
		*url = NULL;
	if (url_len)
		*url_len = 0;
	if (!a || !p || !state || !bound_address || !url)
		return set_err(err, errlen, "authorize: missing URL input");
	if (!a->auth_uri || !a->client_id || !p->challenge[0])
		return set_err(err, errlen,
		               "authorize: account lacks a URL field");

	char redirect[RING_REDIRECT_MAX];
	int written = snprintf(redirect, sizeof redirect, "http://%s%s",
	                       bound_address, callback_path ? callback_path
	                                                    : "/");
	if (written < 0 || (size_t)written >= sizeof redirect)
		return set_err(err, errlen,
		               "authorize: redirect_uri is too long");

	const char *keys[8];
	const char *values[8];
	size_t count = 0;
	keys[count] = "response_type";
	values[count++] = "code";
	keys[count] = "client_id";
	values[count++] = a->client_id;
	keys[count] = "redirect_uri";
	values[count++] = redirect;
	if (a->scopes) {
		keys[count] = "scope";
		values[count++] = a->scopes;
	}
	keys[count] = "state";
	values[count++] = state;
	keys[count] = "code_challenge";
	values[count++] = p->challenge;
	keys[count] = "code_challenge_method";
	values[count++] = "S256";
	if (!no_hint && a->login_hint) {
		keys[count] = "login_hint";
		values[count++] = a->login_hint;
	}

	const char *sep = "?";
	size_t alen = strlen(a->auth_uri);
	if (strchr(a->auth_uri, '?')) {
		char last = a->auth_uri[alen - 1];
		sep = (last == '?' || last == '&') ? "" : "&";
	}

	size_t total = alen;
	if (!add_size(&total, strlen(sep))) {
		return set_err(err, errlen, "authorize: URL is too long");
	}
	for (size_t i = 0; i < count; i++) {
		if (!add_size(&total, strlen(keys[i]) + 1 +
		              encoded_len(values[i])) ||
		    (i + 1 < count && !add_size(&total, 1))) {
			return set_err(err, errlen,
			               "authorize: URL is too long");
		}
	}
	if (total > RING_AUTH_URL_MAX)
		return set_err(err, errlen, "authorize: URL is longer than %d "
		               "bytes", RING_AUTH_URL_MAX);

	char *buf = malloc(total + 1);
	if (!buf)
		return set_err(err, errlen, "authorize: out of memory");
	char *cur = buf;
	put_str(&cur, a->auth_uri);
	put_str(&cur, sep);
	for (size_t i = 0; i < count; i++) {
		if (i)
			put_str(&cur, "&");
		put_str(&cur, keys[i]);
		put_str(&cur, "=");
		cur = encode_into(cur, values[i]);
	}
	*cur = '\0';
	if ((size_t)(cur - buf) != total) {
		ring_wipe(buf, total + 1);
		free(buf);
		return set_err(err, errlen,
		               "authorize: URL length did not match");
	}
	*url = buf;
	if (url_len)
		*url_len = total;
	return 0;
}

int ring_authorize(const struct ring_config *cfg,
                   const struct ring_account *a, bool no_hint,
                   FILE *out, FILE *errs)
{
	if (!cfg || !a || !out || !errs)
		return 1;
	if (!a->client_id) {
		report(errs, "authorize needs client_id; client_id_cmd "
		       "comes in 0.3.3");
		return 1;
	}

	char err[512] = "";
	struct ring_pkce pkce;
	memset(&pkce, 0, sizeof pkce);
	char state[RING_PKCE_LEN + 1] = "";
	if (ring_pkce_make(&pkce, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		return 1;
	}
	if (ring_state_make(state, sizeof state, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		return 1;
	}

	struct ring_listen l;
	memset(&l, 0, sizeof l);
	if (ring_listen_open(&l, cfg->http_listen, a->redirect_uri, err,
	                     sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		return 1;
	}

	char *url = NULL;
	size_t url_len = 0;
	if (ring_auth_url(a, &pkce, state, l.address, l.path, no_hint, &url,
	                  &url_len, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_listen_close(&l);
		ring_pkce_free(&pkce);
		return 1;
	}
	(void)url_len;
	if (fprintf(out, "%s\n", url) < 0 || fflush(out) != 0) {
		report(errs, "cannot print the authorization URL");
		free(url);
		ring_listen_close(&l);
		ring_pkce_free(&pkce);
		return 1;
	}
	free(url);

	struct ring_callback cb;
	memset(&cb, 0, sizeof cb);
	enum ring_listen_result r = ring_listen_wait(&l, state,
		RING_LISTEN_TIMEOUT_MS, &cb, err, sizeof err);
	ring_pkce_free(&pkce);
	ring_wipe(state, sizeof state);
	ring_listen_close(&l);

	int rc = 0;
	switch (r) {
	case RING_LISTEN_OK:
		report(errs, "authorization code received; tokens are not "
		       "stored yet");
		break;
	case RING_LISTEN_OAUTH_ERROR:
		fputs("tam-ring: provider refused sign-in: ", errs);
		print_safe(errs, cb.error, 120);
		if (cb.error_description && *cb.error_description) {
			fputs(" (", errs);
			print_safe(errs, cb.error_description, 200);
			fputc(')', errs);
		}
		fputc('\n', errs);
		rc = 1;
		break;
	case RING_LISTEN_STATE_MISMATCH:
		report(errs, "callback state did not match; try again");
		rc = 1;
		break;
	case RING_LISTEN_TIMEOUT:
		report(errs, "no callback before the five-minute deadline");
		rc = 1;
		break;
	case RING_LISTEN_FAIL:
		report(errs, "%s", err[0] ? err :
		       "the callback listener failed");
		rc = 1;
		break;
	}
	ring_callback_free(&cb);
	return rc;
}
