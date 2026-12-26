/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: transparent access and forced refresh.
 */
#include "access.h"
#include "http.h"
#include "json.h"
#include "record.h"
#include "secret.h"
#include "store.h"
#include "crypt.h"

#include <ctype.h>
#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <tam.h>

static int set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static int set_err(char *err, size_t errlen, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
	return -1;
}

static void report(FILE *errs, const char *fmt, ...)
	TAM_PRINTF(2, 3);

static void report(FILE *errs, const char *fmt, ...)
{
	va_list ap;
	va_start(ap, fmt);
	fputs("tam-ring: ", errs);
	vfprintf(errs, fmt, ap);
	fputc('\n', errs);
	va_end(ap);
}

static void print_safe(FILE *fp, const char *text, size_t limit)
{
	if (!text)
		return;
	for (size_t i = 0; i < limit && text[i]; i++) {
		unsigned char c = (unsigned char)text[i];
		if (c < 0x20 || c == 0x7f)
			fputc('?', fp);
		else
			fputc(c, fp);
	}
}

static char **split_command(const char *command)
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
		return NULL;
	char **argv = calloc(n + 1, sizeof *argv);
	if (!argv)
		return NULL;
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
	char **argv = split_command(command);
	if (!argv)
		return set_err(err, errlen, "%s command is invalid", field);
	tam_exec_opts_t opts = {
		.timeout_ms = 10000,
		.max_output = 4096,
	};
	tam_exec_result_t res = tam_exec_opts((const char *const *)argv, &opts);
	int rc = 0;
	if (res.error)
		rc = set_err(err, errlen, "cannot run %s: %s", field,
		             strerror(res.error));
	else if (res.timed_out)
		rc = set_err(err, errlen, "%s did not finish in 10 seconds", field);
	else if (res.truncated)
		rc = set_err(err, errlen, "%s wrote more than 4096 bytes", field);
	else if (res.exit_code != 0)
		rc = set_err(err, errlen, "%s command failed (exit %d)", field,
		             res.exit_code);
	else {
		size_t start = 0, end = res.stdout_len;
		while (start < end &&
		       isspace((unsigned char)res.stdout_buf[start]))
			start++;
		while (end > start &&
		       isspace((unsigned char)res.stdout_buf[end - 1]))
			end--;
		bool bad = start == end;
		for (size_t i = start; i < end && !bad; i++)
			if (res.stdout_buf[i] < 0x20 || res.stdout_buf[i] == 0x7f)
				bad = true;
		if (bad)
			rc = set_err(err, errlen,
			             "%s command returned no usable value", field);
		else {
			char *copy = malloc(end - start + 1);
			if (!copy)
				rc = set_err(err, errlen, "out of memory");
			else {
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

static bool transient_status(int status)
{
	return status == 408 || status == 429 ||
	       status == 500 || status == 502 ||
	       status == 503 || status == 504;
}

/* Print a password account's stored password. Nothing is sent anywhere. */
static int access_password(const struct ring_config *cfg,
                           const struct ring_account *a, FILE *out,
                           FILE *errs)
{
	char err[512] = "";
	struct ring_token token;
	memset(&token, 0, sizeof token);
	struct ring_crypt crypt;
	struct ring_store store;
	bool found = false;
	int rc = RING_EXIT_TRANSIENT;

	char *state_dir = tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL, false);
	if (!state_dir) {
		report(errs, "cannot find state directory");
		return RING_EXIT_TRANSIENT;
	}
	if (ring_crypt_from_config(cfg, &crypt, err, sizeof err) < 0 ||
	    ring_store_open(&store, state_dir, &crypt, err, sizeof err) < 0) {
		report(errs, "%s", err);
		free(state_dir);
		return RING_EXIT_TRANSIENT;
	}
	int lock_fd = ring_store_lock(&store, a->name, RING_LOCK_TIMEOUT_MS,
	                              err, sizeof err);
	if (lock_fd < 0 ||
	    ring_store_read(&store, a->name, &token, &found,
	                    err, sizeof err) < 0) {
		report(errs, "%s", err);
	} else if (!found || !token.password) {
		report(errs, "no stored password for account '%s'; run tam-ring "
		       "password %s", a->name, a->name);
		rc = RING_EXIT_NEEDS_LOGIN;
	} else if (fprintf(out, "%s\n", token.password) < 0 ||
	           fflush(out) != 0) {
		report(errs, "cannot print the password");
	} else {
		rc = 0;
	}
	ring_store_unlock(lock_fd);
	ring_store_close(&store);
	ring_token_free(&token);
	free(state_dir);
	return rc;
}

int ring_access(const struct ring_config *cfg,
                const struct ring_account *a, bool renew,
                FILE *out, FILE *errs)
{
	if (!cfg || !a || !out || !errs)
		return RING_EXIT_TRANSIENT;
	if (a->kind == RING_KIND_PASSWORD) {
		if (!renew)
			return access_password(cfg, a, out, errs);
		report(errs, "account '%s' uses a password; there is nothing to "
		       "renew", a->name);
		return RING_EXIT_USAGE;
	}

	char err[512] = "";
	struct ring_token token;
	memset(&token, 0, sizeof token);
	char *client_id = NULL;
	char *client_secret = NULL;
	char *state_dir = NULL;
	struct ring_crypt crypt;
	struct ring_store store;
	memset(&crypt, 0, sizeof crypt);
	memset(&store, 0, sizeof store);

	if (a->client_id)
		client_id = strdup(a->client_id);
	else if (a->client_id_cmd &&
	         resolve_command(a->client_id_cmd, "client_id_cmd",
	                         &client_id, err, sizeof err) < 0) {
		report(errs, "%s", err);
		return RING_EXIT_TRANSIENT;
	}
	if (!client_id || !*client_id) {
		report(errs, "account '%s' has no client_id", a->name);
		ring_secret_free(client_id);
		return RING_EXIT_TRANSIENT;
	}
	if (a->client_secret)
		client_secret = strdup(a->client_secret);
	else if (a->client_secret_cmd &&
	         resolve_command(a->client_secret_cmd, "client_secret_cmd",
	                         &client_secret, err, sizeof err) < 0) {
		ring_secret_free(client_id);
		report(errs, "%s", err);
		return RING_EXIT_TRANSIENT;
	}
	if (!a->token_uri || !*a->token_uri) {
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		report(errs, "account '%s' has no token_uri", a->name);
		return RING_EXIT_TRANSIENT;
	}

	state_dir = tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL, false);
	if (!state_dir) {
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		report(errs, "cannot find state directory");
		return RING_EXIT_TRANSIENT;
	}
	if (ring_crypt_from_config(cfg, &crypt, err, sizeof err) < 0) {
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		free(state_dir);
		report(errs, "%s", err);
		return RING_EXIT_TRANSIENT;
	}
	if (ring_store_open(&store, state_dir, &crypt,
	                    err, sizeof err) < 0) {
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		free(state_dir);
		report(errs, "%s", err);
		return RING_EXIT_TRANSIENT;
	}

	int lock_fd = ring_store_lock(&store, a->name, RING_LOCK_TIMEOUT_MS,
	                              err, sizeof err);
	if (lock_fd < 0) {
		ring_store_close(&store);
		ring_secret_free(client_id);
		ring_secret_free(client_secret);
		free(state_dir);
		report(errs, "%s", err);
		return RING_EXIT_TRANSIENT;
	}

	bool found = false;
	int rc = RING_EXIT_TRANSIENT;
	if (ring_store_read(&store, a->name, &token, &found,
	                    err, sizeof err) < 0) {
		report(errs, "%s", err);
		goto done;
	}
	/* An account changed from password to oauth2 still has its password. */
	if (!found || !token.access_token) {
		report(errs, "no stored token for account '%s'; run tam-ring authorize",
		       a->name);
		rc = RING_EXIT_NEEDS_LOGIN;
		goto done;
	}
	time_t now = time(NULL);
	long lead = ring_account_refresh(cfg, a);
	bool need_refresh = renew ||
		token.expires_at == 0 ||
		token.expires_at - (long long)now <= (long long)lead;

	if (!need_refresh) {
		if (fprintf(out, "%s\n", token.access_token) < 0 ||
		    fflush(out) != 0) {
			report(errs, "cannot print the access token");
			goto done;
		}
		rc = 0;
		goto done;
	}
	if (!token.refresh_token || !*token.refresh_token) {
		report(errs, "account '%s' has no refresh token", a->name);
		rc = RING_EXIT_NEEDS_LOGIN;
		goto done;
	}

	struct ring_form_field fields[5];
	fields[0].name = "grant_type";
	fields[0].value = "refresh_token";
	fields[1].name = "refresh_token";
	fields[1].value = token.refresh_token;
	fields[2].name = "client_id";
	fields[2].value = client_id;
	fields[3].name = "client_secret";
	fields[3].value = client_secret;
	size_t n_fields = 3;
	if (client_secret)
		n_fields = 4;

	int status = 0;
	char *body = NULL;
	size_t body_len = 0;
	enum ring_http_result hr = ring_http_post_form(
		a->token_uri, fields, n_fields, RING_HTTP_TIMEOUT_S,
		&status, &body, &body_len, err, sizeof err);
	if (hr != RING_HTTP_OK) {
		report(errs, "%s", err);
		rc = RING_EXIT_TRANSIENT;
		goto http_done;
	}
	if (transient_status(status)) {
		report(errs, "token endpoint returned transient HTTP %d", status);
		rc = RING_EXIT_TRANSIENT;
		goto http_done;
	}

	struct ring_token_response resp;
	memset(&resp, 0, sizeof resp);
	if (ring_token_response_parse(body, body_len, &resp,
	                              err, sizeof err) < 0) {
		report(errs, "%s", err);
		rc = RING_EXIT_TRANSIENT;
		goto response_done;
	}
	if (resp.error) {
		fputs("tam-ring: provider refused renewal: ", errs);
		print_safe(errs, resp.error, 120);
		if (resp.error_description && *resp.error_description) {
			fputs(" (", errs);
			print_safe(errs, resp.error_description, 200);
			fputc(')', errs);
		}
		fputc('\n', errs);
		rc = RING_EXIT_NEEDS_LOGIN;
		goto response_done;
	}
	if (status < 200 || status >= 300) {
		report(errs, "token endpoint returned HTTP %d", status);
		rc = RING_EXIT_NEEDS_LOGIN;
		goto response_done;
	}

	struct ring_token next;
	memset(&next, 0, sizeof next);
	if (ring_token_from_response(&resp, &token, now, &next,
	                             err, sizeof err) < 0) {
		report(errs, "%s", err);
		rc = RING_EXIT_TRANSIENT;
	} else if (ring_store_write(&store, a->name, &next,
	                            err, sizeof err) < 0) {
		report(errs, "%s", err);
		rc = RING_EXIT_TRANSIENT;
	} else if (fprintf(out, "%s\n", next.access_token) < 0 ||
	           fflush(out) != 0) {
		report(errs, "cannot print the access token");
		rc = RING_EXIT_TRANSIENT;
	} else {
		rc = 0;
	}
	ring_token_free(&next);

response_done:
	ring_token_response_free(&resp);
http_done:
	if (body) {
		ring_wipe(body, body_len);
		free(body);
	}

done:
	ring_store_unlock(lock_fd);
	ring_store_close(&store);
	ring_token_free(&token);
	ring_secret_free(client_id);
	ring_secret_free(client_secret);
	free(state_dir);
	return rc;
}
