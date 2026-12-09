/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: browser authorization, code exchange, and token storage
 * (plans/P03, 0.3.4).
 *
 * A URL is built in one buffer of exactly its final size, so no growing
 * buffer leaves copies of a value behind. Only unreserved characters go
 * through unchanged. The client_secret is never part of a URL.
 */
#include "authorize.h"
#include "crypt.h"
#include "http.h"
#include "json.h"
#include "listen.h"
#include "pkce.h"
#include "record.h"
#include "secret.h"
#include "store.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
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

static char **split_command(const char *command, char *err, size_t errlen)
{
	if (!command || !*command)
		return NULL;

	size_t n = 0;
	const char *p = command;
	while (*p) {
		while (isspace((unsigned char)*p))
			p++;
		if (!*p)
			break;
		n++;
		while (*p && !isspace((unsigned char)*p))
			p++;
	}
	if (n == 0 || n > 64)
	{
		set_err(err, errlen, "credential command has too many arguments");
		return NULL;
	}

	char **argv = calloc(n + 1, sizeof *argv);
	if (!argv) {
		set_err(err, errlen, "out of memory");
		return NULL;
	}
	p = command;
	size_t i = 0;
	while (*p) {
		while (isspace((unsigned char)*p))
			p++;
		if (!*p)
			break;
		const char *start = p;
		while (*p && !isspace((unsigned char)*p))
			p++;
		size_t len = (size_t)(p - start);
		argv[i] = malloc(len + 1);
		if (!argv[i]) {
			while (i)
				free(argv[--i]);
			free(argv);
			set_err(err, errlen, "out of memory");
			return NULL;
		}
		memcpy(argv[i], start, len);
		argv[i][len] = '\0';
		i++;
	}
	return argv;
}

static void free_argv(char **argv)
{
	if (!argv)
		return;
	for (size_t i = 0; argv[i]; i++)
		free(argv[i]);
	free(argv);
}

static int resolve_command(const char *command, const char *field,
                           char **value, char *err, size_t errlen)
{
	*value = NULL;
	char **argv = split_command(command, err, errlen);
	if (!argv) {
		if (err && errlen && err[0] == '\0')
			set_err(err, errlen, "%s could not be started", field);
		return -1;
	}

	tam_exec_opts_t opts = {
		.timeout_ms = 10000,
		.max_output = 4096,
	};
	tam_exec_result_t res = tam_exec_opts((const char *const *)argv, &opts);
	int rc = 0;
	if (res.error) {
		rc = set_err(err, errlen, "cannot run %s: %s", field,
		             strerror(res.error));
	} else if (res.timed_out) {
		rc = set_err(err, errlen, "%s did not finish in 10 seconds", field);
	} else if (res.truncated) {
		rc = set_err(err, errlen, "%s wrote more than 4096 bytes", field);
	} else if (res.exit_code != 0) {
		rc = set_err(err, errlen, "%s command failed (exit %d)", field,
		             res.exit_code);
	} else {
		size_t start = 0;
		size_t end = res.stdout_len;
		while (start < end &&
		       (res.stdout_buf[start] == ' ' ||
		        res.stdout_buf[start] == '\t' ||
		        res.stdout_buf[start] == '\r' ||
		        res.stdout_buf[start] == '\n'))
			start++;
		while (end > start &&
		       (res.stdout_buf[end - 1] == ' ' ||
		        res.stdout_buf[end - 1] == '\t' ||
		        res.stdout_buf[end - 1] == '\r' ||
		        res.stdout_buf[end - 1] == '\n'))
			end--;
		bool bad = start == end;
		for (size_t i = start; i < end && !bad; i++)
			if (res.stdout_buf[i] < 0x20 || res.stdout_buf[i] == 0x7f)
				bad = true;
		if (bad) {
			rc = set_err(err, errlen, "%s command returned no usable value",
		             field);
		} else {
			char *copy = malloc(end - start + 1);
			if (!copy) {
				rc = set_err(err, errlen, "out of memory");
			} else {
				memcpy(copy, res.stdout_buf + start, end - start);
				copy[end - start] = '\0';
				*value = copy;
			}
		}
	}
	if (res.stdout_buf)
		ring_wipe(res.stdout_buf, res.stdout_len);
	tam_exec_result_free(&res);
	free_argv(argv);
	return rc;
}

static int make_redirect(const char *bound_address,
                         const char *callback_path,
                         char *redirect, size_t redirect_len,
                         char *err, size_t errlen)
{
	int written = snprintf(redirect, redirect_len, "http://%s%s",
	                       bound_address,
	                       callback_path ? callback_path : "/");
	if (written < 0 || (size_t)written >= redirect_len)
		return set_err(err, errlen,
		               "authorize: redirect_uri is too long");
	return 0;
}

static int listen_timeout_ms(char *err, size_t errlen)
{
	const char *s = getenv("TAM_RING_LISTEN_TIMEOUT_MS");
	if (!s || !*s)
		return RING_LISTEN_TIMEOUT_MS;

	errno = 0;
	char *end = NULL;
	long value = strtol(s, &end, 10);
	if (errno == ERANGE || !end || *end != '\0' ||
	    value < 1 || value > RING_LISTEN_TIMEOUT_MS)
		return set_err(err, errlen,
		               "TAM_RING_LISTEN_TIMEOUT_MS must be 1 to %d",
		               RING_LISTEN_TIMEOUT_MS);
	return (int)value;
}

int ring_authorize(const struct ring_config *cfg,
                   const struct ring_account *a, bool no_hint,
                   FILE *out, FILE *errs)
{
	if (!cfg || !a || !out || !errs)
		return 1;

	char err[512] = "";
	char *client_id = NULL;
	char *client_secret = NULL;
	if (a->client_id) {
		client_id = strdup(a->client_id);
		if (!client_id) {
			report(errs, "authorize: out of memory");
			return 1;
		}
	} else if (resolve_command(a->client_id_cmd,
	                           "client_id_cmd", &client_id,
	                           err, sizeof err) < 0) {
		report(errs, "%s", err);
		return 1;
	}
	if (a->client_secret) {
		client_secret = strdup(a->client_secret);
		if (!client_secret) {
			ring_secret_free(client_id);
			report(errs, "authorize: out of memory");
			return 1;
		}
	} else if (a->client_secret_cmd &&
	           resolve_command(a->client_secret_cmd,
	                           "client_secret_cmd", &client_secret,
	                           err, sizeof err) < 0) {
		ring_secret_free(client_id);
		report(errs, "%s", err);
		return 1;
	}
	struct ring_pkce pkce;
	memset(&pkce, 0, sizeof pkce);
	char state[RING_PKCE_LEN + 1] = "";
	char redirect[RING_REDIRECT_MAX];
	redirect[0] = '\0';
	if (ring_pkce_make(&pkce, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}
	if (ring_state_make(state, sizeof state, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}

	struct ring_listen l;
	memset(&l, 0, sizeof l);
	if (ring_listen_open(&l, cfg->http_listen, a->redirect_uri, err,
	                     sizeof err) < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}

	char *url = NULL;
	size_t url_len = 0;
	if (ring_auth_url(a, &pkce, state, l.address, l.path, no_hint, &url,
	                  &url_len, err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_listen_close(&l);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}
	(void)url_len;
	if (fprintf(out, "%s\n", url) < 0 || fflush(out) != 0) {
		report(errs, "cannot print the authorization URL");
		free(url);
		ring_listen_close(&l);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}
	free(url);
	if (make_redirect(l.address, l.path, redirect, sizeof redirect,
	                  err, sizeof err) < 0) {
		report(errs, "%s", err);
		ring_listen_close(&l);
		ring_pkce_free(&pkce);
		ring_wipe(state, sizeof state);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}

	struct ring_callback cb;
	memset(&cb, 0, sizeof cb);
	int timeout_ms = listen_timeout_ms(err, sizeof err);
	if (timeout_ms < 0) {
		report(errs, "%s", err);
		ring_pkce_free(&pkce);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		return 1;
	}
	enum ring_listen_result r = ring_listen_wait(&l, state,
		timeout_ms, &cb, err, sizeof err);
	ring_wipe(state, sizeof state);
	ring_listen_close(&l);

	int rc = 0;
	switch (r) {
	case RING_LISTEN_OK:
		{
			char *state_dir =
				tam_xdg_path(TAM_XDG_STATE, "tam-ring",
				             NULL, false);
			struct ring_crypt crypt;
			memset(&crypt, 0, sizeof crypt);
			if (!state_dir) {
				report(errs, "authorize: cannot find state directory");
				rc = 1;
			} else if (ring_crypt_from_config(cfg, &crypt,
			                                   err, sizeof err) < 0) {
				report(errs, "%s", err);
				rc = 1;
			} else {
				struct ring_store store;
				memset(&store, 0, sizeof store);
				if (ring_store_open(&store, state_dir, &crypt,
				                    err, sizeof err) < 0) {
					report(errs, "%s", err);
					rc = 1;
				} else {
					int lock_fd = ring_store_lock(
						&store, a->name, RING_LOCK_TIMEOUT_MS,
						err, sizeof err);
					if (lock_fd < 0) {
						report(errs, "%s", err);
						rc = 1;
					} else {
						struct ring_form_field fields[6];
						fields[0].name = "grant_type";
						fields[0].value = "authorization_code";
						fields[1].name = "code";
						fields[1].value = cb.code;
						fields[2].name = "redirect_uri";
						fields[2].value = redirect;
						fields[3].name = "code_verifier";
						fields[3].value = pkce.verifier;
						fields[4].name = "client_id";
						fields[4].value = client_id;
						fields[5].name = "client_secret";
						fields[5].value = client_secret;

						size_t n_fields = 5;
						if (client_secret)
							n_fields = 6;
						int status = 0;
						char *body = NULL;
						size_t body_len = 0;
						enum ring_http_result hr =
							ring_http_post_form(
								a->token_uri, fields, n_fields,
								RING_HTTP_TIMEOUT_S, &status,
								&body, &body_len, err,
								sizeof err);
						if (hr != RING_HTTP_OK) {
							report(errs, "%s", err);
							rc = 1;
						} else {
							struct ring_token_response resp;
							memset(&resp, 0, sizeof resp);
							if (ring_token_response_parse(
							    body, body_len, &resp,
							    err, sizeof err) < 0) {
								report(errs, "%s", err);
								rc = 1;
							} else if (status < 200 ||
							           status >= 300 ||
							           resp.error) {
								if (resp.error) {
									fputs("tam-ring: provider refused "
									      "the exchange: ", errs);
									print_safe(errs, resp.error, 120);
									if (resp.error_description &&
									    *resp.error_description) {
										fputs(" (", errs);
										print_safe(errs,
										           resp.error_description,
										           200);
										fputc(')', errs);
									}
									fputc('\n', errs);
								} else {
									report(errs,
									       "token endpoint returned HTTP %d",
									       status);
								}
								rc = 1;
							} else {
								struct ring_token old;
								struct ring_token new;
								memset(&old, 0, sizeof old);
								memset(&new, 0, sizeof new);
								bool found = false;
								if (ring_store_read(
								    &store, a->name, &old,
								    &found, err, sizeof err) < 0) {
									report(errs, "%s", err);
									rc = 1;
								} else if (ring_token_from_response(
								    &resp, found ? &old : NULL,
								    time(NULL), &new,
								    err, sizeof err) < 0) {
									report(errs, "%s", err);
									rc = 1;
								} else if (ring_store_write(
								    &store, a->name, &new,
								    err, sizeof err) < 0) {
									report(errs, "%s", err);
									rc = 1;
								} else {
									report(errs,
									       "authorization complete");
									rc = 0;
								}
								ring_token_free(&new);
								ring_token_free(&old);
							}
							ring_token_response_free(&resp);
						}
						if (body) {
							ring_wipe(body, body_len);
							free(body);
						}
						ring_store_unlock(lock_fd);
					}
					ring_store_close(&store);
				}
			}
			free(state_dir);
		}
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
		report(errs, "no callback before the listener deadline");
		rc = 1;
		break;
	case RING_LISTEN_FAIL:
		report(errs, "%s", err[0] ? err :
		       "the callback listener failed");
		rc = 1;
		break;
	}
	ring_pkce_free(&pkce);
	ring_callback_free(&cb);
	ring_secret_free(client_id);
	ring_secret_free(client_secret);
	return rc;
}
