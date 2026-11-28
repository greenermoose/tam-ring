/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: HTTPS form posts through curl.
 *
 * curl runs as a child program. The URL and every form field, secrets
 * included, go to it on stdin as a curl config file ("--config -"), so
 * nothing secret is on its command line. "--disable" comes first, so a
 * ~/.curlrc cannot weaken the request.
 *
 * TAM_RING_CURL names another curl program; the tests use it to run a
 * fake curl that answers with canned responses.
 */
#ifndef TAM_RING_HTTP_H
#define TAM_RING_HTTP_H

#include <stddef.h>

#define RING_HTTP_TIMEOUT_S 30
#define RING_HTTP_MAX (64 * 1024)   /* bytes of response body */

struct ring_form_field {
	const char *name;
	const char *value;
};

enum ring_http_result {
	RING_HTTP_OK = 0,      /* a response arrived; see *status */
	RING_HTTP_TRANSPORT,   /* no response: network, TLS, timeout */
	RING_HTTP_LOCAL        /* tam-ring's own failure: bad input, memory */
};

/* POST the fields, form-encoded, to url (https only). On RING_HTTP_OK,
 * *status is the HTTP status and *body a new NUL-terminated buffer of
 * *body_len bytes: a secret, which the caller wipes and frees. Otherwise
 * err says why. */
enum ring_http_result ring_http_post_form(const char *url,
	const struct ring_form_field *fields, size_t n_fields,
	int timeout_s, int *status, char **body, size_t *body_len,
	char *err, size_t errlen);

#endif
