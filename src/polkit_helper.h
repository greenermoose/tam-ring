/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * polkit_helper.h - PAM verification client for polkit-agent-helper-1.
 *
 * Connects to polkit's systemd socket (/run/polkit/agent-helper.socket) on
 * polkit 125+ systems, falling back to spawning the setuid helper binary when
 * the socket is absent. All I/O is non-blocking on tam_loop_t.
 */
#ifndef TAM_RING_POLKIT_HELPER_H
#define TAM_RING_POLKIT_HELPER_H

#include <stdbool.h>
#include <tam_loop.h>

#define RING_POLKIT_DEFAULT_SOCKET "/run/polkit/agent-helper.socket"
#define RING_POLKIT_DEFAULT_HELPER "/usr/lib/polkit-1/polkit-agent-helper-1"

struct ring_polkit_helper;

struct ring_polkit_helper_cbs {
	void (*on_prompt)(const char *prompt, bool echo_off, void *data);
	void (*on_info)(const char *message, void *data);
	void (*on_error)(const char *message, void *data);
	void (*on_complete)(bool authorized, void *data);
};

/*
 * Start a PAM verification session for (username, cookie).
 * socket_path and helper_path may be NULL to use the system defaults.
 * Returns NULL on immediate startup error.
 */
struct ring_polkit_helper *ring_polkit_helper_start(
	tam_loop_t *loop,
	const char *socket_path,
	const char *helper_path,
	const char *username,
	const char *cookie,
	const struct ring_polkit_helper_cbs *cbs,
	void *data);

/*
 * Send a response line (e.g., password) to the helper.
 * Returns 0 on success, -1 on write error.
 */
int ring_polkit_helper_respond(struct ring_polkit_helper *h,
                               const char *response);

/*
 * Cancel and free an in-flight helper session. Safe to call with NULL,
 * and safe to call from inside a callback.
 */
void ring_polkit_helper_free(struct ring_polkit_helper *h);

#endif
