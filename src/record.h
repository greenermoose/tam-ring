/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: one account's tokens, as stored (encrypted) in its state file.
 *
 * The plain text, before encryption, is lines of "name=value":
 *
 *     tam-ring-state=1
 *     access_token=...
 *     refresh_token=...
 *     token_type=Bearer
 *     scope=...
 *     expires_at=1764355200
 *     obtained_at=1764351600
 *
 * A password account's record holds its app password and no token:
 *
 *     tam-ring-state=1
 *     password=...
 *     expires_at=0
 *     obtained_at=1764351600
 */
#ifndef TAM_RING_RECORD_H
#define TAM_RING_RECORD_H

#include "json.h"

#include <stddef.h>
#include <time.h>

#define RING_RECORD_VERSION 1
#define RING_RECORD_MAX (64 * 1024)

/* The longest app password the store takes, in bytes. */
#define RING_PASSWORD_MAX 1024

/* Strings are NULL when absent. Either access_token or password is set,
 * never both. Free with ring_token_free, which wipes the secrets. */
struct ring_token {
	char *password;
	char *access_token;
	char *refresh_token;
	char *token_type;
	char *scope;
	long long expires_at;    /* Unix time; 0: the provider gave no expiry */
	long long obtained_at;   /* Unix time of the response */
};

/* NULL when s may be stored as an app password, else why not: "is empty",
 * "is longer than ..." or "contains a control character". */
const char *ring_password_check(const char *s);

void ring_token_free(struct ring_token *t);

/* The record's plain text in a new buffer (a secret: the caller wipes and
 * frees it). 0, or -1 with err. */
int ring_token_format(const struct ring_token *t, char **out, size_t *len,
                      char *err, size_t errlen);

/* Parse a record's plain text. 0, or -1 with err (never the text). t must
 * be freed either way. */
int ring_token_parse(const char *text, size_t len, struct ring_token *t,
                     char *err, size_t errlen);

/* Build the new record from a successful token response received at
 * `now`. A response without refresh_token keeps old's (providers that do
 * not rotate send none), and one without scope keeps old's. old may be
 * NULL. The response must have access_token and a Bearer token_type and
 * no error. 0, or -1 with err. */
int ring_token_from_response(const struct ring_token_response *resp,
                             const struct ring_token *old, time_t now,
                             struct ring_token *out, char *err,
                             size_t errlen);

#endif
