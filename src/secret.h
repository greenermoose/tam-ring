/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: wiping secrets from memory.
 */
#ifndef TAM_RING_SECRET_H
#define TAM_RING_SECRET_H

#include <stddef.h>

/* Overwrite n bytes at p with zeros in a way the compiler cannot drop. */
void ring_wipe(void *p, size_t n);

/* Wipe a NUL-terminated secret, then free it. NULL is ignored. */
void ring_secret_free(char *s);

#endif
