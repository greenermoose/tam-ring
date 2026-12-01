/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the one-shot callback listener (plans/P03, 0.3.1).
 *
 * A browser login needs a redirect_uri it can reach. tam-ring binds a
 * loopback socket and keeps it until the callback arrives, so no other
 * program can take the port in between. One request ends the flow; a
 * request for another path (a favicon) is answered and the wait goes
 * on, and a deadline ends a wait that never ends.
 *
 * The request line is read into a capped buffer. Only GET on the
 * redirect_uri's path is a callback, and its state must match the one
 * tam-ring sent; a wrong state ends the flow as a mismatch rather than
 * being ignored, so a forged request cannot make the user wait.
 */
#ifndef TAM_RING_LISTEN_H
#define TAM_RING_LISTEN_H

#include <stddef.h>

#define RING_LISTEN_MAX_REQ 8192        /* bytes of request line and headers */
#define RING_LISTEN_TIMEOUT_MS 300000   /* five minutes for the browser */

struct ring_listen {
	int fd;               /* the listening socket, or -1 */
	char address[64];     /* bound "host:port", for the redirect_uri */
	char path[256];       /* the callback path; "/" when not given */
};

enum ring_listen_result {
	RING_LISTEN_OK = 0,           /* the code arrived */
	RING_LISTEN_OAUTH_ERROR,      /* the provider sent an error */
	RING_LISTEN_STATE_MISMATCH,   /* callback with a missing or wrong state */
	RING_LISTEN_TIMEOUT,          /* no callback before the deadline */
	RING_LISTEN_FAIL              /* tam-ring's own failure; see err */
};

struct ring_callback {
	char *code;               /* OK: the one-time code (a secret) */
	char *error;              /* OAUTH_ERROR: the provider's error */
	char *error_description;  /* OAUTH_ERROR: its description, or NULL */
};

/* Bind the callback socket.
 *
 * http_listen is the [general] setting ("host:port", loopback only), or
 * NULL for 127.0.0.1 and an ephemeral port. redirect_uri gives the
 * callback path and, when it has no http_listen to follow, the port to
 * bind. The two must not name different ports.
 *
 * 0, or -1 with err. l is safe to close after a failure. */
int ring_listen_open(struct ring_listen *l, const char *http_listen,
                     const char *redirect_uri, char *err, size_t errlen);

/* Wait up to timeout_ms for the callback. The socket is closed on every
 * return; a second call fails.
 *
 * RING_LISTEN_OK sets cb->code; RING_LISTEN_OAUTH_ERROR sets cb->error
 * and maybe cb->error_description. cb is empty otherwise and must be
 * freed with ring_callback_free either way. expected_state is
 * required. A browser request that is not the callback is answered and
 * does not end the wait. */
enum ring_listen_result ring_listen_wait(struct ring_listen *l,
                                         const char *expected_state,
                                         int timeout_ms,
                                         struct ring_callback *cb,
                                         char *err, size_t errlen);

/* Wipe and free what a wait returned. NULL is ignored. */
void ring_callback_free(struct ring_callback *cb);

/* Close the socket if it is still open. NULL is ignored. */
void ring_listen_close(struct ring_listen *l);

#endif
