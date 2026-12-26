/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: printing an account's credential (plans/P04): an access token,
 * refreshed when needed (0.4.0), or a stored app password (0.4.6).
 */
#ifndef TAM_RING_ACCESS_H
#define TAM_RING_ACCESS_H

#include <stdio.h>

#include "config.h"

#define RING_EXIT_TRANSIENT 1
#define RING_EXIT_USAGE 2
#define RING_EXIT_NEEDS_LOGIN 3

/* Print the account's access token or app password on out. renew forces a
 * token refresh and is only for OAuth2 accounts. 0, or one of the exit
 * statuses above with a message on errs. */
int ring_access(const struct ring_config *cfg,
                const struct ring_account *a, bool renew,
                FILE *out, FILE *errs);

#endif
