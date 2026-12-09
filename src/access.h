/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: transparent access and forced refresh (plans/P04, 0.4.0).
 */
#ifndef TAM_RING_ACCESS_H
#define TAM_RING_ACCESS_H

#include <stdio.h>

#include "config.h"

#define RING_EXIT_TRANSIENT 1
#define RING_EXIT_NEEDS_LOGIN 3

int ring_access(const struct ring_config *cfg,
                const struct ring_account *a, bool renew,
                FILE *out, FILE *errs);

#endif
