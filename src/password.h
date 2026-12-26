/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: reading and storing an app password (plans/P04, 0.4.6).
 */
#ifndef TAM_RING_PASSWORD_H
#define TAM_RING_PASSWORD_H

#include <stddef.h>
#include <stdio.h>

#include "config.h"

/* Read one line from fd, without its ending (\n or \r\n), into a new
 * buffer that the caller wipes and frees. Anything after the line is left
 * alone. 0, or -1 with err; err never holds what was read. */
int ring_password_read_line(int fd, char **out, char *err, size_t errlen);

/* Ask for account a's app password and store it, replacing any old one.
 * On a terminal it asks twice with echo off; otherwise it reads one line
 * from in_fd. Until the new record is written the old one stays. 0, or
 * an exit status from access.h with a message on errs. */
int ring_password(const struct ring_config *cfg,
                  const struct ring_account *a, int in_fd, FILE *errs);

#endif
