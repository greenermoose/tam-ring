/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: PKCE (RFC 7636) and the OAuth2 state value.
 *
 * Both are made from getrandom(2) through libtam and written as
 * base64url without padding, so they go into a URL query as they are.
 * The verifier is a secret until the code exchange and is wiped; the
 * challenge and the state go to the provider and are not secret.
 */
#ifndef TAM_RING_PKCE_H
#define TAM_RING_PKCE_H

#include <stdbool.h>
#include <stddef.h>

#define RING_PKCE_BYTES 32      /* random bytes behind a verifier or state */
#define RING_PKCE_LEN 43        /* base64url of 32 bytes, without padding */
#define RING_VERIFIER_MAX 128   /* RFC 7636 4.1: 43 to 128 characters */

struct ring_pkce {
	char verifier[RING_PKCE_LEN + 1];
	char challenge[RING_PKCE_LEN + 1];
};

/* Make a new verifier and its S256 challenge. 0, or -1 with err. */
int ring_pkce_make(struct ring_pkce *p, char *err, size_t errlen);

/* The S256 challenge for verifier (RFC 7636 4.2): base64url of its
 * SHA-256. A verifier is 43 to 128 unreserved characters. out must hold
 * RING_PKCE_LEN + 1 bytes. 0, or -1 with err. */
int ring_pkce_challenge(const char *verifier, char *out, size_t outlen,
                        char *err, size_t errlen);

/* A new 32-byte state, base64url. out must hold RING_PKCE_LEN + 1
 * bytes. 0, or -1 with err. */
int ring_state_make(char *out, size_t outlen, char *err, size_t errlen);

/* Whether the callback's state equals the one sent, compared in
 * constant time over the length. false when either is NULL or the
 * lengths differ. */
bool ring_state_matches(const char *expected, const char *given);

/* Wipe the verifier and empty the struct. NULL is ignored. */
void ring_pkce_free(struct ring_pkce *p);

#endif
