/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: wiping secrets from memory.
 */
#include "secret.h"

#include <stdlib.h>
#include <string.h>

void ring_wipe(void *p, size_t n)
{
	if (p && n)
		explicit_bzero(p, n);
}

void ring_secret_free(char *s)
{
	if (!s)
		return;
	ring_wipe(s, strlen(s));
	free(s);
}
