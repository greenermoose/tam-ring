/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * polkit_dbus.h - System D-Bus PolicyKit AuthenticationAgent interface.
 *
 * Exports /org/tamlinux/Ring/PolkitAgent on org.freedesktop.PolicyKit1,
 * registers for the user's main logind session (without libsystemd) and again
 * when that session changes, queues BeginAuthentication requests, and handles
 * CancelAuthentication and polkitd restarts.
 */
#ifndef TAM_RING_POLKIT_DBUS_H
#define TAM_RING_POLKIT_DBUS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <tam_loop.h>

#define RING_POLKIT_OBJECT_PATH "/org/tamlinux/Ring/PolkitAgent"

struct ring_polkit_identity {
	char *username;
	char *display_name;
	uint32_t uid;
};

struct ring_polkit_request {
	char *action_id;
	char *message;
	char *icon_name;
	char *detail_line;
	char *cookie;
	struct ring_polkit_identity *identities;
	size_t identity_count;
};

struct ring_polkit_dbus;

struct ring_polkit_dbus_cbs {
	/* Called when the head request becomes active and needs user auth. */
	void (*on_begin)(const struct ring_polkit_request *req, void *data);
	/* Called when polkitd cancels the currently active request. */
	void (*on_cancel)(const char *cookie, void *data);
	/* Called when the system bus disconnects unexpectedly. */
	void (*on_disconnect)(void *data);
};

struct ring_polkit_dbus *ring_polkit_dbus_start(
	tam_loop_t *loop,
	const struct ring_polkit_dbus_cbs *cbs,
	void *data);

/*
 * Complete the currently active request identified by cookie.
 * Sends the D-Bus method return (if authorized) or Error.Cancelled (if not),
 * then activates the next queued request if one is waiting.
 */
void ring_polkit_dbus_finish(struct ring_polkit_dbus *d,
                             const char *cookie,
                             bool authorized,
                             const char *error_message);

/* Unregister from polkitd (best-effort), cancel queued requests, and free. */
void ring_polkit_dbus_stop(struct ring_polkit_dbus *d);

#endif
