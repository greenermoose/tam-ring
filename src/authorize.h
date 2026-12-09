/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the browser authorization URL and command (plans/P03, 0.3.2).
 */
#ifndef TAM_RING_AUTHORIZE_H
#define TAM_RING_AUTHORIZE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#include "config.h"

struct ring_pkce;

#define RING_AUTH_URL_MAX 16384   /* bytes of URL, not counting the NUL */

/* Build the authorization URL in one buffer of its exact size. The
 * redirect_uri parameter uses the bound address ("host:port") and the
 * callback path, so an ephemeral port is filled in. Every value is
 * percent-encoded; no secret goes into the URL.
 *
 * 0 with a new NUL-terminated buffer in *url and its length in *url_len
 * (either may be NULL), or -1 with err. The caller frees *url. */
int ring_auth_url(const struct ring_account *a, const struct ring_pkce *p,
                  const char *state, const char *bound_address,
                  const char *callback_path, bool no_hint,
                  char **url, size_t *url_len, char *err, size_t errlen);

/* Run authorize for account: make PKCE and state, bind the loopback
 * listener, print the URL once, wait for the callback, exchange the code,
 * and store the resulting tokens under the account lock. 0 on success,
 * 1 on failure with a message on errs. */
int ring_authorize(const struct ring_config *cfg,
                   const struct ring_account *a, bool no_hint,
                   FILE *out, FILE *errs);

/* The account with this name, or NULL if there is none. */
const struct ring_account *ring_find_account(const struct ring_config *cfg,
                                              const char *name);

#endif
