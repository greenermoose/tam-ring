/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: one account's tokens, as stored in its state file.
 */
#include "record.h"
#include "secret.h"

#include <limits.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <tam.h>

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

void ring_token_free(struct ring_token *t)
{
	ring_secret_free(t->password);
	ring_secret_free(t->access_token);
	ring_secret_free(t->refresh_token);
	free(t->token_type);
	free(t->scope);
	memset(t, 0, sizeof *t);
}

/* A value fits on one record line: printable, no newline. */
static bool line_safe(const char *s)
{
	for (const unsigned char *c = (const unsigned char *)s; *c; c++)
		if (*c < 0x20 || *c == 0x7f)
			return false;
	return true;
}

const char *ring_password_check(const char *s)
{
	if (!*s)
		return "is empty";
	if (strlen(s) > RING_PASSWORD_MAX)
		return "is longer than 1024 bytes";
	if (!line_safe(s))
		return "contains a control character";
	return NULL;
}

/* A record is one kind or the other: a password, or tokens. */
static bool one_kind(const struct ring_token *t)
{
	if (t->password)
		return !t->access_token && !t->refresh_token &&
		       !t->token_type && !t->scope && t->expires_at == 0 &&
		       !ring_password_check(t->password);
	return t->access_token != NULL;
}

#define N_TEXT 5

int ring_token_format(const struct ring_token *t, char **out, size_t *len,
                      char *err, size_t errlen)
{
	*out = NULL;
	if (!one_kind(t))
		return set_err(err, errlen, "the record needs a token or a "
		               "usable password, not both");
	const char *names[N_TEXT] = { "password", "access_token",
	                              "refresh_token", "token_type", "scope" };
	const char *values[N_TEXT] = { t->password, t->access_token,
	                               t->refresh_token, t->token_type,
	                               t->scope };
	size_t need = 128;
	for (size_t i = 0; i < N_TEXT; i++) {
		if (!values[i])
			continue;
		if (!line_safe(values[i]))
			return set_err(err, errlen, "%s holds a control character",
			               names[i]);
		need += strlen(names[i]) + strlen(values[i]) + 2;
	}
	if (need > RING_RECORD_MAX)
		return set_err(err, errlen, "the record is larger than 64 KiB");

	char *buf = malloc(need);
	if (!buf)
		return set_err(err, errlen, "out of memory");
	size_t n = (size_t)snprintf(buf, need, "tam-ring-state=%d\n",
	                            RING_RECORD_VERSION);
	for (size_t i = 0; i < N_TEXT; i++)
		if (values[i])
			n += (size_t)snprintf(buf + n, need - n, "%s=%s\n", names[i],
			                      values[i]);
	n += (size_t)snprintf(buf + n, need - n,
	                      "expires_at=%lld\nobtained_at=%lld\n",
	                      t->expires_at, t->obtained_at);
	*out = buf;
	*len = n;
	return 0;
}

static int parse_time(const char *v, long long *out)
{
	if (!*v)
		return -1;
	long long x = 0;
	for (const char *p = v; *p; p++) {
		if (*p < '0' || *p > '9')
			return -1;
		if (x > (LLONG_MAX - (*p - '0')) / 10)
			return -1;
		x = x * 10 + (*p - '0');
	}
	*out = x;
	return 0;
}

int ring_token_parse(const char *text, size_t len, struct ring_token *t,
                     char *err, size_t errlen)
{
	memset(t, 0, sizeof *t);
	if (len > RING_RECORD_MAX || memchr(text, '\0', len))
		return set_err(err, errlen, "the record is damaged");

	bool version = false, have_expires = false, have_obtained = false;
	const char *p = text, *end = text + len;
	int line = 0;
	while (p < end) {
		line++;
		const char *nl = memchr(p, '\n', (size_t)(end - p));
		if (!nl)
			return set_err(err, errlen, "record line %d is not ended",
			               line);
		const char *eq = memchr(p, '=', (size_t)(nl - p));
		if (!eq)
			return set_err(err, errlen, "record line %d has no '='",
			               line);
		size_t klen = (size_t)(eq - p);
		char key[32];
		if (klen == 0 || klen >= sizeof key)
			return set_err(err, errlen, "record line %d has a bad name",
			               line);
		memcpy(key, p, klen);
		key[klen] = '\0';
		char *value = strndup(eq + 1, (size_t)(nl - eq - 1));
		if (!value)
			return set_err(err, errlen, "out of memory");

		int rc = 0;
		char **slot = NULL;
		if (line == 1) {
			if (strcmp(key, "tam-ring-state") != 0 ||
			    strcmp(value, "1") != 0)
				rc = set_err(err, errlen, "not a version %d record",
				             RING_RECORD_VERSION);
			version = true;
		} else if (strcmp(key, "password") == 0) {
			slot = &t->password;
		} else if (strcmp(key, "access_token") == 0) {
			slot = &t->access_token;
		} else if (strcmp(key, "refresh_token") == 0) {
			slot = &t->refresh_token;
		} else if (strcmp(key, "token_type") == 0) {
			slot = &t->token_type;
		} else if (strcmp(key, "scope") == 0) {
			slot = &t->scope;
		} else if (strcmp(key, "expires_at") == 0) {
			if (have_expires || parse_time(value, &t->expires_at) < 0)
				rc = set_err(err, errlen, "record line %d is bad", line);
			have_expires = true;
		} else if (strcmp(key, "obtained_at") == 0) {
			if (have_obtained || parse_time(value, &t->obtained_at) < 0)
				rc = set_err(err, errlen, "record line %d is bad", line);
			have_obtained = true;
		} else {
			rc = set_err(err, errlen, "record line %d has an unknown name",
			             line);
		}
		if (slot && rc == 0) {
			if (*slot) {
				rc = set_err(err, errlen, "record line %d repeats a name",
				             line);
			} else {
				*slot = value;
				value = NULL;
			}
		}
		ring_secret_free(value);
		if (rc < 0)
			return -1;
		p = nl + 1;
	}
	if (!version || !have_expires || !have_obtained || !one_kind(t))
		return set_err(err, errlen, "the record is incomplete");
	return 0;
}

static int dup_into(char **slot, const char *s)
{
	if (!s)
		return 0;
	*slot = strdup(s);
	return *slot ? 0 : -1;
}

int ring_token_from_response(const struct ring_token_response *resp,
                             const struct ring_token *old, time_t now,
                             struct ring_token *out, char *err,
                             size_t errlen)
{
	memset(out, 0, sizeof *out);
	if (resp->error)
		return set_err(err, errlen, "the provider refused the request");
	if (!resp->access_token || !*resp->access_token)
		return set_err(err, errlen, "the response has no access_token");
	/* RFC 6749 5.1 requires token_type; tam-ring hands out bearer
	 * tokens only (XOAUTH2, OAUTHBEARER). */
	if (!resp->token_type || strcasecmp(resp->token_type, "Bearer") != 0)
		return set_err(err, errlen, "the token is not a Bearer token");

	const char *refresh = resp->refresh_token && *resp->refresh_token
	                          ? resp->refresh_token
	                          : (old ? old->refresh_token : NULL);
	const char *scope = resp->scope ? resp->scope
	                                : (old ? old->scope : NULL);
	if (dup_into(&out->access_token, resp->access_token) < 0 ||
	    dup_into(&out->refresh_token, refresh) < 0 ||
	    dup_into(&out->token_type, "Bearer") < 0 ||
	    dup_into(&out->scope, scope) < 0) {
		ring_token_free(out);
		return set_err(err, errlen, "out of memory");
	}
	out->obtained_at = (long long)now;
	out->expires_at = resp->has_expires_in
	                      ? (long long)now + resp->expires_in
	                      : 0;
	return 0;
}
