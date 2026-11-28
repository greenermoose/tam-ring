/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: a strict reader for OAuth2 token responses (RFC 6749 5.1,
 * 5.2, RFC 8628 3.5).
 *
 * The whole text is checked as JSON (RFC 8259), with a size and depth
 * limit. Only top-level members are kept, and only the ones tam-ring
 * uses; others are checked and skipped. A repeated member is an error.
 */
#ifndef TAM_RING_JSON_H
#define TAM_RING_JSON_H

#include <stdbool.h>
#include <stddef.h>

#define RING_JSON_MAX   (64 * 1024)  /* bytes */
#define RING_JSON_DEPTH 16
#define RING_EXPIRES_MAX (10L * 365 * 86400)  /* ten years, in seconds */

/* Strings are NULL when absent. The token members are secrets: free the
 * struct with ring_token_response_free, which wipes them. */
struct ring_token_response {
	char *access_token;
	char *refresh_token;
	char *token_type;
	char *scope;
	char *error;
	char *error_description;
	long expires_in;        /* seconds; valid when has_expires_in */
	bool has_expires_in;
	long interval;          /* device flow polling interval (P05) */
	bool has_interval;
};

/* Parse len bytes of text. 0 on success; -1 with a reason in err that
 * never repeats the text. resp must be freed either way. */
int ring_token_response_parse(const char *text, size_t len,
                              struct ring_token_response *resp,
                              char *err, size_t errlen);

void ring_token_response_free(struct ring_token_response *resp);

#endif
