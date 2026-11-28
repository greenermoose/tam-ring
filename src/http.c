/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: HTTPS form posts through curl.
 */
#include "http.h"
#include "secret.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>

static enum ring_http_result set_err(enum ring_http_result r, char *err,
                                     size_t errlen, const char *fmt, ...)
	TAM_PRINTF(4, 5);

static enum ring_http_result set_err(enum ring_http_result r, char *err,
                                     size_t errlen, const char *fmt, ...)
{
	if (err && errlen) {
		va_list ap;
		va_start(ap, fmt);
		vsnprintf(err, errlen, fmt, ap);
		va_end(ap);
	}
	return r;
}

/* Write `name = "<a><b>"` and a newline at out (or only count it when
 * out is NULL), escaping as curl's config parser expects. -1 when a
 * value holds a control character. */
static long emit_line(char *out, const char *name, const char *a,
                      const char *b)
{
	size_t n = 0;
#define PUT(ch) do { if (out) out[n] = (ch); n++; } while (0)
	for (const char *p = name; *p; p++)
		PUT(*p);
	PUT(' ');
	PUT('=');
	PUT(' ');
	PUT('"');
	const char *parts[2] = { a, b };
	for (int i = 0; i < 2; i++) {
		for (const char *p = parts[i]; p && *p; p++) {
			unsigned char c = (unsigned char)*p;
			if (c < 0x20 || c == 0x7f)
				return -1;
			if (c == '"' || c == '\\')
				PUT('\\');
			PUT((char)c);
		}
	}
	PUT('"');
	PUT('\n');
#undef PUT
	return (long)n;
}

/* The whole curl config, or only its length when out is NULL. */
static long emit_config(char *out, const char *url,
                        const struct ring_form_field *fields, size_t n_fields)
{
	long total = 0, n;
	if ((n = emit_line(out, "url", url, NULL)) < 0)
		return -1;
	total += n;
	for (size_t i = 0; i < n_fields; i++) {
		/* data-urlencode "name=value" encodes the value part. A name
		 * is a fixed OAuth parameter; it must not hold '='. */
		char name_eq[64];
		size_t nl = strlen(fields[i].name);
		if (nl == 0 || nl + 2 > sizeof name_eq ||
		    strchr(fields[i].name, '='))
			return -1;
		memcpy(name_eq, fields[i].name, nl);
		name_eq[nl] = '=';
		name_eq[nl + 1] = '\0';
		n = emit_line(out ? out + total : NULL, "data-urlencode", name_eq,
		              fields[i].value);
		if (n < 0)
			return -1;
		total += n;
	}
	n = emit_line(out ? out + total : NULL, "header",
	              "Accept: application/json", NULL);
	if (n < 0)
		return -1;
	return total + n;
}

enum ring_http_result ring_http_post_form(const char *url,
	const struct ring_form_field *fields, size_t n_fields,
	int timeout_s, int *status, char **body, size_t *body_len,
	char *err, size_t errlen)
{
	*body = NULL;
	*body_len = 0;
	*status = 0;
	if (strncmp(url, "https://", 8) != 0)
		return set_err(RING_HTTP_LOCAL, err, errlen,
		               "refusing a token endpoint that is not https://");

	/* Built once at its exact size, so no growing buffer leaves a copy
	 * of a secret behind. */
	long cfg_len = emit_config(NULL, url, fields, n_fields);
	if (cfg_len < 0)
		return set_err(RING_HTTP_LOCAL, err, errlen,
		               "a request field holds a control character");
	char *cfg = malloc((size_t)cfg_len + 1);
	if (!cfg)
		return set_err(RING_HTTP_LOCAL, err, errlen, "out of memory");
	emit_config(cfg, url, fields, n_fields);
	cfg[cfg_len] = '\0';

	const char *program = getenv("TAM_RING_CURL");
	if (!program || !*program)
		program = "curl";
	char max_time[16];
	snprintf(max_time, sizeof max_time, "%d",
	         timeout_s > 0 ? timeout_s : RING_HTTP_TIMEOUT_S);
	const char *const argv[] = {
		program, "--disable", "--config", "-",
		"--silent", "--show-error",
		"--proto", "=https", "--proto-redir", "=https",
		"--max-time", max_time,
		"--write-out", "\n%{http_code}",
		NULL
	};
	tam_exec_opts_t opts = {
		.timeout_ms = (timeout_s > 0 ? timeout_s : RING_HTTP_TIMEOUT_S)
		              * 1000 + 5000,
		.input = cfg,
		.input_len = (size_t)cfg_len,
		.max_output = RING_HTTP_MAX + 16,
	};
	tam_exec_result_t res = tam_exec_opts(argv, &opts);
	ring_wipe(cfg, (size_t)cfg_len);
	free(cfg);

	enum ring_http_result r = RING_HTTP_OK;
	if (res.error) {
		r = set_err(RING_HTTP_LOCAL, err, errlen, "cannot run %s: %s",
		            program, strerror(res.error));
	} else if (res.timed_out) {
		r = set_err(RING_HTTP_TRANSPORT, err, errlen,
		            "%s did not finish in time", program);
	} else if (res.truncated) {
		r = set_err(RING_HTTP_TRANSPORT, err, errlen,
		            "the response is larger than 64 KiB");
	} else if (res.exit_code != 0) {
		size_t n = res.stderr_buf ? strcspn(res.stderr_buf, "\n") : 0;
		r = set_err(RING_HTTP_TRANSPORT, err, errlen,
		            "%s failed (exit %d)%s%.*s", program, res.exit_code,
		            n ? ": " : "", (int)(n > 160 ? 160 : n),
		            n ? res.stderr_buf : "");
	} else {
		/* stdout is the body, a newline, then the status code. */
		char *nl = NULL;
		for (size_t i = res.stdout_len; res.stdout_buf && i > 0; i--)
			if (res.stdout_buf[i - 1] == '\n') {
				nl = res.stdout_buf + i - 1;
				break;
			}
		const char *code = nl ? nl + 1 : NULL;
		size_t code_len = nl ? res.stdout_len - (size_t)(code - res.stdout_buf)
		                     : 0;
		bool ok = code_len == 3;
		for (size_t i = 0; ok && i < 3; i++)
			ok = code[i] >= '0' && code[i] <= '9';
		if (!ok || code[0] == '0') {
			r = set_err(RING_HTTP_TRANSPORT, err, errlen,
			            "%s gave no HTTP status", program);
		} else {
			size_t blen = (size_t)(nl - res.stdout_buf);
			char *copy = malloc(blen + 1);
			if (!copy) {
				r = set_err(RING_HTTP_LOCAL, err, errlen,
				            "out of memory");
			} else {
				memcpy(copy, res.stdout_buf, blen);
				copy[blen] = '\0';
				*body = copy;
				*body_len = blen;
				*status = (code[0] - '0') * 100 + (code[1] - '0') * 10 +
				          (code[2] - '0');
			}
		}
	}
	/* The body holds tokens; libtam does not wipe its buffers (B2). */
	if (res.stdout_buf)
		ring_wipe(res.stdout_buf, res.stdout_len);
	tam_exec_result_free(&res);
	return r;
}
