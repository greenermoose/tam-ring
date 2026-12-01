/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: PKCE (RFC 7636) and the OAuth2 state value.
 *
 * A verifier or a state is 32 random bytes from getrandom(2), written
 * as base64url without padding: 43 characters. The S256 challenge is
 * the base64url of the verifier's SHA-256. Every buffer that holds the
 * random bytes or the verifier's text is wiped before it is reused.
 */
#include "pkce.h"
#include "secret.h"

#include <errno.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <tam.h>

#define B64_32_LEN 44   /* 32 bytes with the one '=' padding, no NUL */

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

/* Base64url, no padding: the standard alphabet with '+' as '-' and
 * '/' as '_'. Only ever used on 32 bytes here. */
static int b64url_32(const unsigned char in[RING_PKCE_BYTES], char *out,
                     size_t outlen, char *err, size_t errlen)
{
	if (!out || outlen < RING_PKCE_LEN + 1)
		return set_err(err, errlen, "pkce: output buffer too small");

	char enc[B64_32_LEN + 1];
	tam_b64_encode(in, RING_PKCE_BYTES, enc);

	size_t j = 0;
	size_t i;
	for (i = 0; enc[i] != '\0' && enc[i] != '='; i++) {
		char c = enc[i];
		if (c == '+')
			c = '-';
		else if (c == '/')
			c = '_';
		out[j++] = c;
	}
	out[j] = '\0';
	ring_wipe(enc, sizeof enc);

	if (j != RING_PKCE_LEN)
		return set_err(err, errlen, "pkce: base64url gave %zu, want %d",
		               j, RING_PKCE_LEN);
	return 0;
}

static bool unreserved(unsigned char c)
{
	return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') ||
	       (c >= '0' && c <= '9') || c == '-' || c == '.' ||
	       c == '_' || c == '~';
}

int ring_pkce_challenge(const char *verifier, char *out, size_t outlen,
                        char *err, size_t errlen)
{
	if (!verifier)
		return set_err(err, errlen, "pkce: no verifier");

	size_t len = strlen(verifier);
	if (len < RING_PKCE_LEN || len > RING_VERIFIER_MAX)
		return set_err(err, errlen,
		               "pkce: verifier is %zu characters, want 43 to 128",
		               len);
	size_t i;
	for (i = 0; i < len; i++) {
		if (!unreserved((unsigned char)verifier[i]))
			return set_err(err, errlen,
			               "pkce: verifier character %zu is not "
			               "unreserved", i);
	}

	uint8_t digest[TAM_SHA256_LEN];
	tam_sha256_t ctx;
	tam_sha256_init(&ctx);
	tam_sha256_update(&ctx, verifier, len);
	tam_sha256_final(&ctx, digest);
	int rc = b64url_32(digest, out, outlen, err, errlen);
	ring_wipe(digest, sizeof digest);
	return rc;
}

int ring_pkce_make(struct ring_pkce *p, char *err, size_t errlen)
{
	if (!p)
		return set_err(err, errlen, "pkce: no struct");

	unsigned char rnd[RING_PKCE_BYTES];
	if (tam_random_bytes(rnd, sizeof rnd) < 0) {
		ring_wipe(rnd, sizeof rnd);
		return set_err(err, errlen, "pkce: no random bytes: %s",
		               strerror(errno));
	}
	int rc = b64url_32(rnd, p->verifier, sizeof p->verifier, err, errlen);
	ring_wipe(rnd, sizeof rnd);
	if (rc < 0) {
		ring_pkce_free(p);
		return rc;
	}
	rc = ring_pkce_challenge(p->verifier, p->challenge,
	                         sizeof p->challenge, err, errlen);
	if (rc < 0)
		ring_pkce_free(p);
	return rc;
}

int ring_state_make(char *out, size_t outlen, char *err, size_t errlen)
{
	unsigned char rnd[RING_PKCE_BYTES];
	if (tam_random_bytes(rnd, sizeof rnd) < 0) {
		ring_wipe(rnd, sizeof rnd);
		return set_err(err, errlen, "state: no random bytes: %s",
		               strerror(errno));
	}
	int rc = b64url_32(rnd, out, outlen, err, errlen);
	ring_wipe(rnd, sizeof rnd);
	return rc;
}

bool ring_state_matches(const char *expected, const char *given)
{
	if (!expected || !given)
		return false;
	size_t n = strlen(expected);
	if (n == 0 || strlen(given) != n)
		return false;
	return tam_timingsafe_eq(expected, given, n);
}

void ring_pkce_free(struct ring_pkce *p)
{
	if (!p)
		return;
	ring_wipe(p, sizeof *p);
}
