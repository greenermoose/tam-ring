/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring printenv: show resolved paths and settings, secrets hidden.
 */
#ifndef TAM_RING_PRINTENV_H
#define TAM_RING_PRINTENV_H

#include "config.h"

#include <stdbool.h>
#include <stdio.h>

struct ring_env {
	const char *version;
	const char *config_path;   /* NULL when no base directory is known */
	bool config_found;
	const char *state_dir;     /* NULL when no base directory is known */
};

/* Write the environment and config to out, in tam-ring.ini's own form.
 * A client_secret is printed as "(set, hidden)". */
void ring_printenv(FILE *out, const struct ring_env *env,
                   const struct ring_config *cfg);

#endif
