/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * polkit_ui.h - Native tam-atom modal overlay prompt for PolicyKit.
 *
 * Displays a centered Tamarack-styled dialog card over a full-screen
 * translucent dim scrim on ATOM_LAYER_OVERLAY with exclusive keyboard focus.
 */
#ifndef TAM_RING_POLKIT_UI_H
#define TAM_RING_POLKIT_UI_H

#include "polkit_dbus.h"
#include <stdbool.h>

struct ring_polkit_ui;

struct ring_polkit_ui_cbs {
	/* User submitted a response (password or echo-on text). */
	void (*on_submit)(const char *response, void *data);
	/* User cancelled via Cancel button, Escape, or window close. */
	void (*on_cancel)(void *data);
	/* User picked a different identity from the dropdown. */
	void (*on_identity_changed)(size_t index, void *data);
};

/* Load the polkit scrim & card styles into tam-atom's active theme. */
void ring_polkit_ui_init_theme(void);

/*
 * Open the modal PolicyKit overlay for req.
 * If offscreen_w/h > 0, creates an offscreen window (for tests/screenshots).
 * initial_identity is the index in req->identities to select initially.
 */
struct ring_polkit_ui *ring_polkit_ui_open(
	const struct ring_polkit_request *req,
	size_t initial_identity,
	int offscreen_w,
	int offscreen_h,
	const struct ring_polkit_ui_cbs *cbs,
	void *data);

/* Update the prompt label, secret masking mode, clear and focus the entry. */
void ring_polkit_ui_set_prompt(struct ring_polkit_ui *ui,
                               const char *prompt,
                               bool echo_off);

/* Show a PAM_TEXT_INFO line (e.g., fingerprint or FIDO2 touch prompt). */
void ring_polkit_ui_set_info(struct ring_polkit_ui *ui, const char *message);

/* Show a PAM_ERROR_MSG or failure line in danger style. */
void ring_polkit_ui_set_error(struct ring_polkit_ui *ui, const char *message);

/* Disable/enable inputs while waiting for polkit-agent-helper-1. */
void ring_polkit_ui_set_busy(struct ring_polkit_ui *ui, bool busy);

/* Render an offscreen prompt to a PPM file (returns 0 on success). */
int ring_polkit_ui_save_ppm(struct ring_polkit_ui *ui, const char *path);

/* Close and free the prompt window (wiping the secret entry). */
void ring_polkit_ui_close(struct ring_polkit_ui *ui);

#endif
