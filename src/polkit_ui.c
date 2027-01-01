/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "polkit_ui.h"
#include "secret.h"

#include <atom/atom.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef TAM_RING_VERSION
#define TAM_RING_VERSION "unknown"
#endif

struct ring_polkit_ui {
	struct ring_polkit_ui_cbs cbs;
	void *data;
	atom_widget *win;
	atom_widget *identity_dd;
	atom_widget *info_label;
	atom_widget *error_label;
	atom_widget *prompt_label;
	atom_widget *entry;
	atom_widget *cancel_btn;
	atom_widget *auth_btn;
	bool busy;
	bool closing;
};

void ring_polkit_ui_init_theme(void)
{
	struct atom_theme theme = *atom_theme_get();
	atom_theme_load_string(&theme,
		"[style]\n"
		"window.polkit-scrim.bg = #00000080\n"
		"window.polkit-scrim.padding = 0\n"
		"box.polkit-center.bg = #00000000\n"
		"box.polkit-center.padding = 0\n"
		"box.polkit-card.bg = surface\n"
		"box.polkit-card.border = border\n"
		"box.polkit-card.radius = 10\n"
		"box.polkit-card.padding = 24\n");
	atom_theme_set(&theme);
}

static void show_guide(void *data)
{
	struct ring_polkit_ui *ui = data;
	static const tam_tui_action_t rows[] = {
		{"next", "Next or previous control", {"Tab", "Shift+Tab"}, 0},
		{"use", "Send the password or press the button", {"Enter"}, 0},
		{"cancel", "Refuse the request and close", {"Escape"}, 0},
	};
	atom_guide_open(ui->win, &(tam_guide_t){
		.program = "tam-ring", .version = TAM_RING_VERSION,
		.context = "Permission request",
		.intro = "A program asks to do something that needs a password. "
			"Check the message, then type the password or cancel.",
		.extra = rows, .count = sizeof rows / sizeof rows[0],
		.self_contained = true });
}

static bool absorb_scrim_press(atom_widget *hit, int x, int y, void *data)
{
	(void)x;
	(void)y;
	struct ring_polkit_ui *ui = data;
	/* Keep the dialog strictly modal: stray clicks on the scrim do not dismiss
	 * or steal focus from the entry. */
	if (hit == ui->win && ui->entry && !ui->busy) {
		atom_focus(ui->entry);
		return true;
	}
	return false;
}

static void on_submit_action(atom_widget *w, void *data)
{
	(void)w;
	struct ring_polkit_ui *ui = data;
	if (!ui || ui->busy || ui->closing || !ui->entry)
		return;
	const char *raw = atom_entry_text_get(ui->entry);
	char *copy = strdup(raw ? raw : "");
	if (!copy)
		return;
	atom_entry_text_set(ui->entry, "");
	ring_polkit_ui_set_busy(ui, true);
	if (ui->cbs.on_submit)
		ui->cbs.on_submit(copy, ui->data);
	ring_wipe(copy, strlen(copy));
	free(copy);
}

static void on_cancel_action(atom_widget *w, void *data)
{
	(void)w;
	struct ring_polkit_ui *ui = data;
	if (!ui || ui->closing)
		return;
	if (ui->cbs.on_cancel)
		ui->cbs.on_cancel(ui->data);
}

static void on_window_close(atom_widget *w, void *data)
{
	(void)w;
	struct ring_polkit_ui *ui = data;
	if (!ui || ui->closing)
		return;
	if (ui->cbs.on_cancel)
		ui->cbs.on_cancel(ui->data);
}

static void on_identity_selected(atom_widget *w, void *data)
{
	struct ring_polkit_ui *ui = data;
	if (!ui || ui->closing || !ui->cbs.on_identity_changed)
		return;
	size_t idx = atom_dropdown_selected_get(w);
	if (idx != (size_t)-1)
		ui->cbs.on_identity_changed(idx, ui->data);
}

struct ring_polkit_ui *ring_polkit_ui_open(
	const struct ring_polkit_request *req,
	size_t initial_identity,
	int offscreen_w,
	int offscreen_h,
	const struct ring_polkit_ui_cbs *cbs,
	void *data)
{
	if (!req || !cbs)
		return NULL;
	struct ring_polkit_ui *ui = calloc(1, sizeof *ui);
	if (!ui)
		return NULL;
	ui->cbs = *cbs;
	ui->data = data;

	if (offscreen_w > 0 && offscreen_h > 0) {
		ui->win = atom_win_offscreen(offscreen_w, offscreen_h, 120);
		if (!ui->win) {
			free(ui);
			return NULL;
		}
		atom_style(ui->win, "polkit-scrim");
	} else {
		unsigned anchors = ATOM_ANCHOR_TOP | ATOM_ANCHOR_BOTTOM |
		                   ATOM_ANCHOR_LEFT | ATOM_ANCHOR_RIGHT;
		ui->win = atom_layer_add("tam-ring-polkit", 0, ATOM_LAYER_OVERLAY,
		                         anchors, 0, 0);
		if (!ui->win) {
			free(ui);
			return NULL;
		}
		(void)atom_layer_alpha_enable(ui->win);
		atom_style(ui->win, "polkit-scrim");
		atom_layer_exclusive_zone_set(ui->win, -1);
		atom_layer_keyboard_set(ui->win, true);
		atom_win_press_set(ui->win, absorb_scrim_press, ui);
	}

	atom_on(ui->win, ATOM_CLOSE, on_window_close, ui);
	atom_win_key(ui->win, 0, ATOM_KEY_ESC, on_cancel_action, ui);
	atom_guide_bind(ui->win, show_guide, ui);

	/* Full-screen centering wrapper holding the centered modal card. */
	atom_widget *center = atom_box_add(ui->win, ATOM_VERTICAL);
	atom_style(center, "polkit-center");
	atom_expand(center, 1, 1);

	atom_widget *top_spacer = atom_box_add(center, ATOM_VERTICAL);
	atom_style(top_spacer, "polkit-center");
	atom_expand(top_spacer, 1, 1);

	atom_widget *mid_row = atom_box_add(center, ATOM_HORIZONTAL);
	atom_style(mid_row, "polkit-center");
	atom_expand(mid_row, 1, 0);

	atom_widget *left_spacer = atom_box_add(mid_row, ATOM_HORIZONTAL);
	atom_style(left_spacer, "polkit-center");
	atom_expand(left_spacer, 1, 0);

	atom_widget *card = atom_box_add(mid_row, ATOM_VERTICAL);
	atom_style(card, "polkit-card");
	atom_box_spacing_set(card, 12);
	atom_min_size(card, 460, 0);

	atom_widget *right_spacer = atom_box_add(mid_row, ATOM_HORIZONTAL);
	atom_style(right_spacer, "polkit-center");
	atom_expand(right_spacer, 1, 0);

	atom_widget *bot_spacer = atom_box_add(center, ATOM_VERTICAL);
	atom_style(bot_spacer, "polkit-center");
	atom_expand(bot_spacer, 1, 1);

	/* Header */
	atom_widget *title = atom_label_add(card, "Authentication Required");
	atom_style(title, "title");

	if (req->message && *req->message) {
		atom_widget *msg = atom_label_add(card, req->message);
		atom_label_wrap_set(msg, true);
	}

	if (req->detail_line && *req->detail_line) {
		atom_widget *det = atom_label_add(card, req->detail_line);
		atom_style(det, "muted");
		atom_label_wrap_set(det, true);
	}

	atom_separator_add(card);

	/* Identity display or selector */
	if (req->identity_count > 1) {
		atom_widget *id_row = atom_box_add(card, ATOM_HORIZONTAL);
		atom_box_spacing_set(id_row, 10);
		atom_box_padding_set(id_row, 0);
		atom_widget *id_lbl = atom_label_add(id_row, "Identity:");
		atom_style(id_lbl, "muted");
		atom_align(id_lbl, ATOM_START, ATOM_CENTER);

		const char **labels = calloc(req->identity_count, sizeof(*labels));
		if (labels) {
			for (size_t i = 0; i < req->identity_count; i++) {
				labels[i] = req->identities[i].display_name
					? req->identities[i].display_name
					: req->identities[i].username;
			}
			ui->identity_dd = atom_dropdown_add(id_row, labels, req->identity_count);
			free(labels);
			if (ui->identity_dd) {
				atom_expand(ui->identity_dd, 1, 0);
				if (initial_identity < req->identity_count)
					atom_dropdown_selected_set(ui->identity_dd, initial_identity);
				atom_on(ui->identity_dd, ATOM_SELECTED, on_identity_selected, ui);
			}
		}
	} else if (req->identity_count == 1) {
		const char *who = req->identities[0].display_name
			? req->identities[0].display_name
			: req->identities[0].username;
		char id_buf[256];
		snprintf(id_buf, sizeof id_buf, "Authenticating as %s", who ? who : "");
		atom_widget *id_lbl = atom_label_add(card, id_buf);
		atom_style(id_lbl, "muted");
	}

	/* PAM info and error messages (hidden until populated) */
	ui->info_label = atom_label_add(card, "");
	atom_style(ui->info_label, "info");
	atom_label_wrap_set(ui->info_label, true);
	atom_visible_set(ui->info_label, false);

	ui->error_label = atom_label_add(card, "");
	atom_style(ui->error_label, "danger");
	atom_label_wrap_set(ui->error_label, true);
	atom_visible_set(ui->error_label, false);

	/* Password / response prompt */
	ui->prompt_label = atom_label_add(card, "Password:");
	atom_style(ui->prompt_label, "small");

	ui->entry = atom_entry_add(card);
	atom_entry_secret_set(ui->entry, true);
	atom_entry_placeholder_set(ui->entry, "Enter password");
	atom_expand(ui->entry, 1, 0);
	atom_on(ui->entry, ATOM_ACTIVATED, on_submit_action, ui);

	/* Action buttons */
	atom_widget *btn_row = atom_box_add(card, ATOM_HORIZONTAL);
	atom_box_spacing_set(btn_row, 10);
	atom_box_padding_set(btn_row, 0);

	atom_widget *btn_spacer = atom_box_add(btn_row, ATOM_HORIZONTAL);
	atom_style(btn_spacer, "polkit-center");
	atom_expand(btn_spacer, 1, 0);

	ui->cancel_btn = atom_button_add(btn_row, "Cancel");
	atom_on(ui->cancel_btn, ATOM_CLICKED, on_cancel_action, ui);

	ui->auth_btn = atom_button_add(btn_row, "Authenticate");
	atom_style(ui->auth_btn, "accent");
	atom_on(ui->auth_btn, ATOM_CLICKED, on_submit_action, ui);

	atom_focus(ui->entry);
	return ui;
}

void ring_polkit_ui_set_prompt(struct ring_polkit_ui *ui,
                               const char *prompt,
                               bool echo_off)
{
	if (!ui || ui->closing)
		return;
	if (ui->prompt_label)
		atom_label_text_set(ui->prompt_label, (prompt && *prompt) ? prompt : "Password:");
	if (ui->entry) {
		atom_entry_secret_set(ui->entry, echo_off);
		atom_entry_placeholder_set(ui->entry, echo_off ? "Enter password" : "Enter response");
		atom_entry_text_set(ui->entry, "");
		atom_entry_editable_set(ui->entry, true);
	}
	ring_polkit_ui_set_busy(ui, false);
	if (ui->entry)
		atom_focus(ui->entry);
}

void ring_polkit_ui_set_info(struct ring_polkit_ui *ui, const char *message)
{
	if (!ui || ui->closing || !ui->info_label)
		return;
	bool show = (message && *message);
	atom_label_text_set(ui->info_label, show ? message : "");
	atom_visible_set(ui->info_label, show);
}

void ring_polkit_ui_set_error(struct ring_polkit_ui *ui, const char *message)
{
	if (!ui || ui->closing || !ui->error_label)
		return;
	bool show = (message && *message);
	atom_label_text_set(ui->error_label, show ? message : "");
	atom_visible_set(ui->error_label, show);
}

void ring_polkit_ui_set_busy(struct ring_polkit_ui *ui, bool busy)
{
	if (!ui || ui->closing)
		return;
	ui->busy = busy;
	if (ui->entry)
		atom_entry_editable_set(ui->entry, !busy);
	if (ui->auth_btn)
		atom_disabled_set(ui->auth_btn, busy);
	if (ui->identity_dd)
		atom_disabled_set(ui->identity_dd, busy);
}

int ring_polkit_ui_save_ppm(struct ring_polkit_ui *ui, const char *path)
{
	if (!ui || !ui->win || !path)
		return -1;
	const struct atom_surface *s = atom_win_render(ui->win);
	if (!s || !s->px || s->w <= 0 || s->h <= 0)
		return -1;
	FILE *fp = fopen(path, "wb");
	if (!fp)
		return -1;
	fprintf(fp, "P6\n%d %d\n255\n", s->w, s->h);
	for (int y = 0; y < s->h; y++) {
		for (int x = 0; x < s->w; x++) {
			uint32_t p = s->px[y * s->stride + x];
			unsigned char rgb[3] = {
				(unsigned char)((p >> 16) & 0xff),
				(unsigned char)((p >> 8) & 0xff),
				(unsigned char)(p & 0xff)
			};
			if (fwrite(rgb, 1, 3, fp) != 3) {
				fclose(fp);
				return -1;
			}
		}
	}
	return fclose(fp) == 0 ? 0 : -1;
}

void ring_polkit_ui_close(struct ring_polkit_ui *ui)
{
	if (!ui)
		return;
	ui->closing = true;
	if (ui->entry)
		atom_entry_text_set(ui->entry, "");
	if (ui->win) {
		atom_del(ui->win);
		ui->win = NULL;
	}
	free(ui);
}
