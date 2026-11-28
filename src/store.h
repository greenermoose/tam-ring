/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the token store (arch/pizauth-evaluation.md, "The lock").
 *
 * Each account has two files in the state directory:
 *
 *     <account>.lock    empty; only ever locked, never replaced
 *     <account>.state   the encrypted record, replaced atomically
 *
 * Hold the account's lock across every read that may lead to a write.
 */
#ifndef TAM_RING_STORE_H
#define TAM_RING_STORE_H

#include "crypt.h"
#include "record.h"

#include <stdbool.h>
#include <stddef.h>

#define RING_LOCK_TIMEOUT_MS 20000
#define RING_STATE_MAX (256 * 1024)  /* bytes of cipher text */

struct ring_store {
	char *dir;
	const struct ring_crypt *crypt;
};

/* Use dir as the state directory, creating it with mode 0700 when
 * missing. An existing directory must be ours and closed to group and
 * others. 0, or -1 with err. */
int ring_store_open(struct ring_store *s, const char *dir,
                    const struct ring_crypt *crypt, char *err,
                    size_t errlen);

void ring_store_close(struct ring_store *s);

/* Lock the account, waiting up to timeout_ms. A descriptor for
 * ring_store_unlock, or -1 with err (errno EWOULDBLOCK on timeout). */
int ring_store_lock(const struct ring_store *s, const char *account,
                    int timeout_ms, char *err, size_t errlen);
void ring_store_unlock(int fd);

/* Read and decrypt the account's record. *found is false (and 0 is
 * returned) when there is none yet. 0, or -1 with err; t must be freed
 * either way. */
int ring_store_read(const struct ring_store *s, const char *account,
                    struct ring_token *t, bool *found, char *err,
                    size_t errlen);

/* Encrypt and write the account's record, replacing the old one in one
 * step (mode 0600). 0, or -1 with err. */
int ring_store_write(const struct ring_store *s, const char *account,
                     const struct ring_token *t, char *err, size_t errlen);

/* Whether the account has a state file, without decrypting it. */
bool ring_store_has(const char *dir, const char *account);

#endif
