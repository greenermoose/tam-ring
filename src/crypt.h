/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: encrypting and decrypting state files.
 *
 * The store calls a backend through struct ring_crypt, so tests can use
 * their own. tam-ring itself has one backend in 0.2.0: gpg, run as a
 * child program with the plain text on its stdin or stdout, never on
 * its command line.
 */
#ifndef TAM_RING_CRYPT_H
#define TAM_RING_CRYPT_H

#include "config.h"

#include <stddef.h>

#define RING_GPG_TIMEOUT_MS 60000   /* room for a pinentry prompt */

struct ring_crypt {
	/* 0, or -1 with err. *out is a new buffer the caller frees; for
	 * decrypt it is a secret, NUL-terminated, to be wiped. */
	int (*encrypt)(const struct ring_crypt *c, const char *in, size_t len,
	               char **out, size_t *out_len, char *err, size_t errlen);
	int (*decrypt)(const struct ring_crypt *c, const char *in, size_t len,
	               char **out, size_t *out_len, char *err, size_t errlen);
	const char *program;     /* gpg: the program to run */
	const char *recipient;   /* gpg: the key to encrypt to */
};

/* The backend the config names. The config must outlive c. 0, or -1
 * with err (for example no gpg_recipient, or a backend not built yet). */
int ring_crypt_from_config(const struct ring_config *cfg,
                           struct ring_crypt *c, char *err, size_t errlen);

/* The gpg backend; program is "gpg" unless the caller names another. */
void ring_crypt_gpg(struct ring_crypt *c, const char *program,
                    const char *recipient);

#endif
