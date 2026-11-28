/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: a strict reader for OAuth2 token responses.
 *
 * A recursive-descent checker for RFC 8259 JSON that keeps the top-level
 * string and integer members named in json.h. Every string it builds may
 * be a token, so each is wiped before it is freed, including strings it
 * only skips.
 */
#include "json.h"
#include "secret.h"

#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct reader {
	const char *p;
	const char *end;
	char *err;
	size_t errlen;
	bool failed;
};

static int fail(struct reader *r, const char *why)
{
	if (!r->failed && r->err && r->errlen)
		snprintf(r->err, r->errlen, "token response: %s", why);
	r->failed = true;
	return -1;
}

static void skip_ws(struct reader *r)
{
	while (r->p < r->end &&
	       (*r->p == ' ' || *r->p == '\t' || *r->p == '\n' || *r->p == '\r'))
		r->p++;
}

static int hex4(struct reader *r, uint32_t *out)
{
	if (r->end - r->p < 4)
		return fail(r, "a \\u escape is cut short");
	uint32_t v = 0;
	for (int i = 0; i < 4; i++) {
		char c = r->p[i];
		v <<= 4;
		if (c >= '0' && c <= '9')
			v |= (uint32_t)(c - '0');
		else if (c >= 'a' && c <= 'f')
			v |= (uint32_t)(c - 'a' + 10);
		else if (c >= 'A' && c <= 'F')
			v |= (uint32_t)(c - 'A' + 10);
		else
			return fail(r, "a \\u escape has a non-hex digit");
	}
	r->p += 4;
	*out = v;
	return 0;
}

/* Append a code point as UTF-8; the buffer has room (see read_string). */
static size_t put_utf8(char *o, uint32_t c)
{
	if (c < 0x80) {
		o[0] = (char)c;
		return 1;
	}
	if (c < 0x800) {
		o[0] = (char)(0xc0 | (c >> 6));
		o[1] = (char)(0x80 | (c & 0x3f));
		return 2;
	}
	if (c < 0x10000) {
		o[0] = (char)(0xe0 | (c >> 12));
		o[1] = (char)(0x80 | ((c >> 6) & 0x3f));
		o[2] = (char)(0x80 | (c & 0x3f));
		return 3;
	}
	o[0] = (char)(0xf0 | (c >> 18));
	o[1] = (char)(0x80 | ((c >> 12) & 0x3f));
	o[2] = (char)(0x80 | ((c >> 6) & 0x3f));
	o[3] = (char)(0x80 | (c & 0x3f));
	return 4;
}

/* Read a string at r->p (which is '"'). *out gets a NUL-terminated copy
 * (the caller wipes and frees it), or stays NULL with an error. */
static int read_string(struct reader *r, char **out, size_t *out_len)
{
	*out = NULL;
	r->p++; /* the opening quote */
	/* Escapes never grow: "\uXXXX" (6 bytes) gives at most 3 bytes, and a
	 * surrogate pair (12 bytes) gives 4. So the raw span is enough. */
	const char *q = r->p;
	while (q < r->end && *q != '"') {
		if (*q == '\\')
			q++;
		q++;
	}
	if (q >= r->end)
		return fail(r, "a string is not closed");
	size_t cap = (size_t)(q - r->p) + 1;
	char *buf = malloc(cap);
	if (!buf)
		return fail(r, "out of memory");
	size_t n = 0;

	while (*r->p != '"') {
		unsigned char c = (unsigned char)*r->p;
		if (c < 0x20) {
			ring_wipe(buf, cap);
			free(buf);
			return fail(r, "a string holds a control character");
		}
		if (c != '\\') {
			buf[n++] = (char)c;
			r->p++;
			continue;
		}
		r->p++;
		char e = *r->p++;
		uint32_t cp;
		switch (e) {
		case '"': buf[n++] = '"'; break;
		case '\\': buf[n++] = '\\'; break;
		case '/': buf[n++] = '/'; break;
		case 'b': buf[n++] = '\b'; break;
		case 'f': buf[n++] = '\f'; break;
		case 'n': buf[n++] = '\n'; break;
		case 'r': buf[n++] = '\r'; break;
		case 't': buf[n++] = '\t'; break;
		case 'u':
			if (hex4(r, &cp) < 0)
				goto bad;
			if (cp >= 0xdc00 && cp <= 0xdfff) {
				fail(r, "a string has a lone low surrogate");
				goto bad;
			}
			if (cp >= 0xd800 && cp <= 0xdbff) {
				uint32_t lo;
				if (r->end - r->p < 2 || r->p[0] != '\\' ||
				    r->p[1] != 'u') {
					fail(r, "a string has a lone high surrogate");
					goto bad;
				}
				r->p += 2;
				if (hex4(r, &lo) < 0)
					goto bad;
				if (lo < 0xdc00 || lo > 0xdfff) {
					fail(r, "a string has a bad surrogate pair");
					goto bad;
				}
				cp = 0x10000 + ((cp - 0xd800) << 10) + (lo - 0xdc00);
			}
			if (cp == 0) {
				fail(r, "a string holds \\u0000");
				goto bad;
			}
			n += put_utf8(buf + n, cp);
			break;
		default:
			fail(r, "a string has an unknown escape");
			goto bad;
		}
	}
	r->p++; /* the closing quote */
	buf[n] = '\0';
	*out = buf;
	if (out_len)
		*out_len = n;
	return 0;
bad:
	ring_wipe(buf, cap);
	free(buf);
	return -1;
}

static int skip_value(struct reader *r, int depth);

/* A number at r->p. With an integer target, it must be a plain
 * non-negative integer no larger than max. */
static int read_number(struct reader *r, long *out, long max)
{
	const char *s = r->p;
	if (r->p < r->end && *r->p == '-')
		r->p++;
	if (r->p >= r->end)
		return fail(r, "a number is cut short");
	if (*r->p == '0')
		r->p++;
	else if (*r->p >= '1' && *r->p <= '9')
		while (r->p < r->end && *r->p >= '0' && *r->p <= '9')
			r->p++;
	else
		return fail(r, "a number has no digits");
	bool integer = true;
	if (r->p < r->end && *r->p == '.') {
		integer = false;
		r->p++;
		if (r->p >= r->end || *r->p < '0' || *r->p > '9')
			return fail(r, "a number has no digits after '.'");
		while (r->p < r->end && *r->p >= '0' && *r->p <= '9')
			r->p++;
	}
	if (r->p < r->end && (*r->p == 'e' || *r->p == 'E')) {
		integer = false;
		r->p++;
		if (r->p < r->end && (*r->p == '+' || *r->p == '-'))
			r->p++;
		if (r->p >= r->end || *r->p < '0' || *r->p > '9')
			return fail(r, "a number has no exponent digits");
		while (r->p < r->end && *r->p >= '0' && *r->p <= '9')
			r->p++;
	}
	if (!out)
		return 0;
	if (!integer || *s == '-')
		return fail(r, "a count of seconds is not a whole number");
	long v = 0;
	for (const char *d = s; d < r->p; d++) {
		if (v > (max - (*d - '0')) / 10)
			return fail(r, "a count of seconds is too large");
		v = v * 10 + (*d - '0');
	}
	*out = v;
	return 0;
}

static int literal(struct reader *r, const char *word)
{
	size_t n = strlen(word);
	if ((size_t)(r->end - r->p) < n || memcmp(r->p, word, n) != 0)
		return fail(r, "not valid JSON");
	r->p += n;
	return 0;
}

static int skip_container(struct reader *r, int depth, char close)
{
	if (depth >= RING_JSON_DEPTH)
		return fail(r, "nested too deeply");
	r->p++;
	skip_ws(r);
	if (r->p < r->end && *r->p == close) {
		r->p++;
		return 0;
	}
	for (;;) {
		skip_ws(r);
		if (close == '}') {
			if (r->p >= r->end || *r->p != '"')
				return fail(r, "an object key is not a string");
			char *key;
			if (read_string(r, &key, NULL) < 0)
				return -1;
			ring_secret_free(key);
			skip_ws(r);
			if (r->p >= r->end || *r->p != ':')
				return fail(r, "an object key has no ':'");
			r->p++;
		}
		if (skip_value(r, depth + 1) < 0)
			return -1;
		skip_ws(r);
		if (r->p < r->end && *r->p == ',') {
			r->p++;
			continue;
		}
		if (r->p < r->end && *r->p == close) {
			r->p++;
			return 0;
		}
		return fail(r, "a ',' or closing bracket is missing");
	}
}

static int skip_value(struct reader *r, int depth)
{
	skip_ws(r);
	if (r->p >= r->end)
		return fail(r, "a value is missing");
	switch (*r->p) {
	case '"': {
		char *s;
		if (read_string(r, &s, NULL) < 0)
			return -1;
		ring_secret_free(s);
		return 0;
	}
	case '{':
		return skip_container(r, depth, '}');
	case '[':
		return skip_container(r, depth, ']');
	case 't':
		return literal(r, "true");
	case 'f':
		return literal(r, "false");
	case 'n':
		return literal(r, "null");
	default:
		return read_number(r, NULL, 0);
	}
}

struct member {
	const char *key;
	size_t str_off;    /* offset of a char * member, or SIZE_MAX */
	size_t num_off;    /* offset of a long member, or SIZE_MAX */
	size_t has_off;    /* offset of its bool */
};

#define STR(k) { #k, offsetof(struct ring_token_response, k), SIZE_MAX, 0 }
#define NUM(k) { #k, SIZE_MAX, offsetof(struct ring_token_response, k), \
                 offsetof(struct ring_token_response, has_##k) }

static const struct member members[] = {
	STR(access_token), STR(refresh_token), STR(token_type), STR(scope),
	STR(error), STR(error_description), NUM(expires_in), NUM(interval),
};

static int read_member(struct reader *r, struct ring_token_response *resp,
                       const char *key)
{
	for (size_t i = 0; i < sizeof members / sizeof members[0]; i++) {
		const struct member *m = &members[i];
		if (strcmp(key, m->key) != 0)
			continue;
		char *base = (char *)resp;
		if (m->str_off != SIZE_MAX) {
			char **slot = (char **)(void *)(base + m->str_off);
			if (*slot)
				return fail(r, "a member is repeated");
			if (r->p >= r->end || *r->p != '"')
				return fail(r, "a text member is not a string");
			size_t n;
			if (read_string(r, slot, &n) < 0)
				return -1;
			if (strlen(*slot) != n)
				return fail(r, "a string holds a NUL");
			return 0;
		}
		bool *has = (bool *)(void *)(base + m->has_off);
		if (*has)
			return fail(r, "a member is repeated");
		/* Some servers send expires_in as a string ("3600"). */
		long *slot = (long *)(void *)(base + m->num_off);
		if (r->p < r->end && *r->p == '"') {
			char *s;
			if (read_string(r, &s, NULL) < 0)
				return -1;
			struct reader sub = { s, s + strlen(s), NULL, 0, false };
			int rc = read_number(&sub, slot, RING_EXPIRES_MAX);
			bool whole = rc == 0 && sub.p == sub.end && *s;
			free(s);
			if (!whole)
				return fail(r, "a count of seconds is not a whole "
				               "number");
		} else if (read_number(r, slot, RING_EXPIRES_MAX) < 0) {
			return -1;
		}
		*has = true;
		return 0;
	}
	/* Not one tam-ring uses: check it and move on. A repeat of an
	 * unknown member is not detected. */
	return skip_value(r, 1);
}

int ring_token_response_parse(const char *text, size_t len,
                              struct ring_token_response *resp,
                              char *err, size_t errlen)
{
	memset(resp, 0, sizeof *resp);
	struct reader r = { text, text + len, err, errlen, false };
	if (len > RING_JSON_MAX)
		return fail(&r, "larger than 64 KiB");
	if (memchr(text, '\0', len))
		return fail(&r, "holds a NUL byte");
	skip_ws(&r);
	if (r.p >= r.end || *r.p != '{')
		return fail(&r, "not a JSON object");
	r.p++;
	skip_ws(&r);
	if (r.p < r.end && *r.p == '}') {
		r.p++;
	} else {
		for (;;) {
			skip_ws(&r);
			if (r.p >= r.end || *r.p != '"')
				return fail(&r, "an object key is not a string");
			char *key;
			if (read_string(&r, &key, NULL) < 0)
				return -1;
			skip_ws(&r);
			if (r.p >= r.end || *r.p != ':') {
				free(key);
				return fail(&r, "an object key has no ':'");
			}
			r.p++;
			skip_ws(&r);
			int rc = read_member(&r, resp, key);
			free(key);
			if (rc < 0)
				return -1;
			skip_ws(&r);
			if (r.p < r.end && *r.p == ',') {
				r.p++;
				continue;
			}
			if (r.p < r.end && *r.p == '}') {
				r.p++;
				break;
			}
			return fail(&r, "a ',' or '}' is missing");
		}
	}
	skip_ws(&r);
	if (r.p != r.end)
		return fail(&r, "text follows the object");
	return 0;
}

void ring_token_response_free(struct ring_token_response *resp)
{
	ring_secret_free(resp->access_token);
	ring_secret_free(resp->refresh_token);
	free(resp->token_type);
	free(resp->scope);
	free(resp->error);
	free(resp->error_description);
	memset(resp, 0, sizeof *resp);
}
