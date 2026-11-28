/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: encrypting and decrypting state files with gpg.
 */
#include "crypt.h"
#include "secret.h"

#include <stdarg.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>

#define GPG_MAX_OUTPUT (256 * 1024)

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

/* The first line of gpg's stderr, for an error message. gpg's messages
 * name keys and files, never the data it was given. */
static void first_line(const tam_exec_result_t *res, char *buf, size_t n)
{
	buf[0] = '\0';
	if (!res->stderr_buf || n == 0)
		return;
	size_t len = strcspn(res->stderr_buf, "\n");
	if (len >= n)
		len = n - 1;
	memcpy(buf, res->stderr_buf, len);
	buf[len] = '\0';
}

/* Run gpg with in on stdin; on success, take its stdout. secret_out says
 * the output is plain text to wipe. */
static int run_gpg(const struct ring_crypt *c, const char *const argv[],
                   const char *in, size_t len, bool secret_out, char **out,
                   size_t *out_len, char *err, size_t errlen)
{
	*out = NULL;
	tam_exec_opts_t opts = {
		.timeout_ms = RING_GPG_TIMEOUT_MS,
		.input = in,
		.input_len = len,
		.max_output = GPG_MAX_OUTPUT,
	};
	tam_exec_result_t res = tam_exec_opts(argv, &opts);
	int rc = 0;
	char why[200];
	if (res.error) {
		rc = set_err(err, errlen, "cannot run %s: %s", c->program,
		             strerror(res.error));
	} else if (res.timed_out) {
		rc = set_err(err, errlen, "%s did not finish in %d seconds",
		             c->program, RING_GPG_TIMEOUT_MS / 1000);
	} else if (res.truncated) {
		rc = set_err(err, errlen, "%s wrote more than expected",
		             c->program);
	} else if (res.exit_code != 0) {
		first_line(&res, why, sizeof why);
		rc = set_err(err, errlen, "%s failed (exit %d)%s%s", c->program,
		             res.exit_code, why[0] ? ": " : "", why);
	} else {
		/* An exact copy, so the result buffer can be wiped and freed. */
		char *copy = malloc(res.stdout_len + 1);
		if (!copy) {
			rc = set_err(err, errlen, "out of memory");
		} else {
			memcpy(copy, res.stdout_buf, res.stdout_len);
			copy[res.stdout_len] = '\0';
			*out = copy;
			*out_len = res.stdout_len;
		}
	}
	/* libtam does not wipe its buffers (B2): wipe what is left here. */
	if (secret_out && res.stdout_buf)
		ring_wipe(res.stdout_buf, res.stdout_len);
	tam_exec_result_free(&res);
	return rc;
}

static int gpg_encrypt(const struct ring_crypt *c, const char *in,
                       size_t len, char **out, size_t *out_len, char *err,
                       size_t errlen)
{
	const char *const argv[] = {
		c->program, "--batch", "--quiet", "--no-tty", "--yes",
		"--encrypt", "--recipient", c->recipient, NULL
	};
	return run_gpg(c, argv, in, len, false, out, out_len, err, errlen);
}

static int gpg_decrypt(const struct ring_crypt *c, const char *in,
                       size_t len, char **out, size_t *out_len, char *err,
                       size_t errlen)
{
	const char *const argv[] = {
		c->program, "--batch", "--quiet", "--no-tty", "--decrypt", NULL
	};
	return run_gpg(c, argv, in, len, true, out, out_len, err, errlen);
}

void ring_crypt_gpg(struct ring_crypt *c, const char *program,
                    const char *recipient)
{
	c->encrypt = gpg_encrypt;
	c->decrypt = gpg_decrypt;
	c->program = program ? program : "gpg";
	c->recipient = recipient;
}

int ring_crypt_from_config(const struct ring_config *cfg,
                           struct ring_crypt *c, char *err, size_t errlen)
{
	memset(c, 0, sizeof *c);
	switch (cfg->backend) {
	case RING_BACKEND_GPG:
		if (!cfg->gpg_recipient)
			return set_err(err, errlen, "[storage] needs gpg_recipient: "
			               "the gpg key to encrypt tokens to");
		ring_crypt_gpg(c, NULL, cfg->gpg_recipient);
		return 0;
	case RING_BACKEND_SECRET_TOOL:
		break;
	}
	return set_err(err, errlen, "the secret-tool backend comes in 0.5.0; "
	               "use gpg");
}
