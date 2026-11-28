/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The one assertion the unit tests share.
 */
#ifndef TAM_RING_TEST_CHECK_H
#define TAM_RING_TEST_CHECK_H

#include <stdio.h>

static int failures;

#define CHECK(cond) do { \
	if (!(cond)) { \
		fprintf(stderr, "%s:%d: CHECK failed: %s\n", \
		        __FILE__, __LINE__, #cond); \
		failures++; \
	} \
} while (0)

static int finish(const char *name)
{
	if (failures) {
		fprintf(stderr, "%s: %d failure(s)\n", name, failures);
		return 1;
	}
	printf("%s: all passed\n", name);
	return 0;
}

#endif
