/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring-polkit: Native Wayland PolicyKit authentication agent for Tamlinux.
 *
 * Built with tam-atom and libtam-dbus (zero GTK, zero GLib, zero GNOME).
 */
#include "polkit_dbus.h"
#include "polkit_helper.h"
#include "polkit_ui.h"

#include <atom/atom.h>
#include <errno.h>
#include <fcntl.h>
#include <pwd.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
#include <unistd.h>

#ifndef TAM_RING_VERSION
#define TAM_RING_VERSION "unknown"
#endif

#define MAX_AUTH_ATTEMPTS 3

struct agent_app {
	struct ring_polkit_dbus *dbus;
	struct ring_polkit_ui *ui;
	struct ring_polkit_helper *helper;
	const struct ring_polkit_request *active_req;
	size_t selected_identity;
	unsigned attempts;
	bool preview;
};

static int sig_pipe[2] = { -1, -1 };

static void on_exit_signal(int sig)
{
	(void)sig;
	if (sig_pipe[1] >= 0) {
		char b = 1;
		ssize_t r = write(sig_pipe[1], &b, 1);
		(void)r;
	}
}

static void on_signal_pipe(int fd, unsigned events, void *data)
{
	(void)events;
	(void)data;
	char buf[16];
	while (read(fd, buf, sizeof buf) > 0)
		;
	atom_quit(0);
}

static void usage(FILE *fp)
{
	fprintf(fp,
		"usage: tam-ring-polkit [options]\n"
		"\n"
		"Native Wayland PolicyKit authentication agent for Tamlinux.\n"
		"\n"
		"Options:\n"
		"  --preview            show a sample prompt overlay without D-Bus\n"
		"  --screenshot FILE    render a sample offscreen prompt to PPM and exit\n"
		"  --version            print the version\n"
		"  -h, --help           print this help\n");
}

static void start_helper_for_active(struct agent_app *app);

static void close_active_session(struct agent_app *app)
{
	ring_polkit_helper_free(app->helper);
	app->helper = NULL;
	ring_polkit_ui_close(app->ui);
	app->ui = NULL;
	app->active_req = NULL;
	app->attempts = 0;
}

static void on_helper_prompt(const char *prompt, bool echo_off, void *data)
{
	struct agent_app *app = data;
	if (app->ui)
		ring_polkit_ui_set_prompt(app->ui, prompt, echo_off);
}

static void on_helper_info(const char *message, void *data)
{
	struct agent_app *app = data;
	if (app->ui)
		ring_polkit_ui_set_info(app->ui, message);
}

static void on_helper_error(const char *message, void *data)
{
	struct agent_app *app = data;
	if (app->ui)
		ring_polkit_ui_set_error(app->ui, message);
}

static void on_helper_complete(bool authorized, void *data)
{
	struct agent_app *app = data;
	if (!app->active_req)
		return;
	char *cookie = strdup(app->active_req->cookie);

	if (authorized) {
		close_active_session(app);
		if (cookie) {
			ring_polkit_dbus_finish(app->dbus, cookie, true, NULL);
			free(cookie);
		}
		return;
	}

	/* Authentication failed: allow retry up to MAX_AUTH_ATTEMPTS. */
	app->attempts++;
	ring_polkit_helper_free(app->helper);
	app->helper = NULL;

	if (app->attempts < MAX_AUTH_ATTEMPTS && app->ui) {
		ring_polkit_ui_set_error(app->ui, "Authentication failed. Please try again.");
		start_helper_for_active(app);
		free(cookie);
		return;
	}

	close_active_session(app);
	if (cookie) {
		ring_polkit_dbus_finish(app->dbus, cookie, false,
		                        "Authentication failed");
		free(cookie);
	}
}

static void start_helper_for_active(struct agent_app *app)
{
	if (!app->active_req || app->selected_identity >= app->active_req->identity_count)
		return;
	const char *user = app->active_req->identities[app->selected_identity].username;
	struct ring_polkit_helper_cbs cbs = {
		.on_prompt = on_helper_prompt,
		.on_info = on_helper_info,
		.on_error = on_helper_error,
		.on_complete = on_helper_complete,
	};
	ring_polkit_helper_free(app->helper);
	app->helper = ring_polkit_helper_start(
		atom_main_loop(), NULL, NULL, user, app->active_req->cookie, &cbs, app);
	if (!app->helper) {
		if (app->ui)
			ring_polkit_ui_set_error(app->ui, "Failed to start polkit authentication helper.");
		char *cookie = strdup(app->active_req->cookie);
		close_active_session(app);
		if (cookie) {
			ring_polkit_dbus_finish(app->dbus, cookie, false,
			                        "Failed to start polkit helper");
			free(cookie);
		}
	}
}

static void on_ui_submit(const char *response, void *data)
{
	struct agent_app *app = data;
	if (app->preview) {
		atom_quit(0);
		return;
	}
	if (!app->helper)
		return;
	if (app->ui)
		ring_polkit_ui_set_error(app->ui, NULL);
	if (ring_polkit_helper_respond(app->helper, response) < 0) {
		if (app->ui)
			ring_polkit_ui_set_error(app->ui, "Lost connection to authentication helper.");
	}
}

static void on_ui_cancel(void *data)
{
	struct agent_app *app = data;
	if (app->preview) {
		atom_quit(0);
		return;
	}
	if (!app->active_req)
		return;
	char *cookie = strdup(app->active_req->cookie);
	close_active_session(app);
	if (cookie) {
		ring_polkit_dbus_finish(app->dbus, cookie, false,
		                        "Authentication cancelled by user");
		free(cookie);
	}
}

static void on_ui_identity_changed(size_t index, void *data)
{
	struct agent_app *app = data;
	if (app->preview || !app->active_req || index >= app->active_req->identity_count)
		return;
	if (index == app->selected_identity)
		return;
	app->selected_identity = index;
	app->attempts = 0;
	if (app->ui) {
		ring_polkit_ui_set_error(app->ui, NULL);
		ring_polkit_ui_set_info(app->ui, NULL);
	}
	start_helper_for_active(app);
}

static size_t pick_default_identity(const struct ring_polkit_request *req)
{
	uid_t self = getuid();
	for (size_t i = 0; i < req->identity_count; i++) {
		if (req->identities[i].uid == (uint32_t)self)
			return i;
	}
	return 0;
}

static void on_dbus_begin(const struct ring_polkit_request *req, void *data)
{
	struct agent_app *app = data;
	close_active_session(app);

	app->active_req = req;
	app->selected_identity = pick_default_identity(req);
	app->attempts = 0;

	struct ring_polkit_ui_cbs ui_cbs = {
		.on_submit = on_ui_submit,
		.on_cancel = on_ui_cancel,
		.on_identity_changed = on_ui_identity_changed,
	};
	app->ui = ring_polkit_ui_open(req, app->selected_identity, 0, 0, &ui_cbs, app);
	if (!app->ui) {
		char *cookie = strdup(req->cookie);
		app->active_req = NULL;
		if (cookie) {
			ring_polkit_dbus_finish(app->dbus, cookie, false,
			                        "Could not open Wayland prompt");
			free(cookie);
		}
		return;
	}
	start_helper_for_active(app);
}

static void on_dbus_cancel(const char *cookie, void *data)
{
	struct agent_app *app = data;
	if (app->active_req && strcmp(app->active_req->cookie, cookie) == 0)
		close_active_session(app);
}

static void on_dbus_disconnect(void *data)
{
	struct agent_app *app = data;
	fprintf(stderr, "tam-ring-polkit: system D-Bus disconnected, exiting\n");
	close_active_session(app);
	atom_quit(1);
}

/*
 * The compositor closes the display at logout, sometimes before systemd's
 * SIGTERM arrives. That is a normal end. A display error still returns 1.
 */
static int run_until_quit(void)
{
	int rc = atom_run();
	return atom_display_closed() ? 0 : rc;
}

static int run_preview(const char *screenshot_path)
{
	struct passwd *pw = getpwuid(getuid());
	struct ring_polkit_identity ids[2] = {
		{
			.username = pw ? pw->pw_name : "fred",
			.display_name = pw ? pw->pw_name : "fred",
			.uid = (uint32_t)getuid(),
		},
		{
			.username = "root",
			.display_name = "root",
			.uid = 0,
		},
	};
	struct ring_polkit_request req = {
		.action_id = "org.tamlinux.native.admin",
		.message = "Authentication is required to run `/usr/bin/true` as the super user",
		.icon_name = "",
		.detail_line = "org.tamlinux.native.admin — /usr/bin/true",
		.cookie = "preview-cookie",
		.identities = ids,
		.identity_count = 2,
	};

	struct agent_app app = { .preview = true };
	struct ring_polkit_ui_cbs ui_cbs = {
		.on_submit = on_ui_submit,
		.on_cancel = on_ui_cancel,
		.on_identity_changed = on_ui_identity_changed,
	};
	int ow = screenshot_path ? 800 : 0;
	int oh = screenshot_path ? 600 : 0;
	app.ui = ring_polkit_ui_open(&req, 0, ow, oh, &ui_cbs, &app);
	if (!app.ui) {
		fprintf(stderr, "tam-ring-polkit: could not open preview: %s\n",
		        atom_error());
		return 1;
	}
	ring_polkit_ui_set_info(app.ui, "Place your finger on the reader or enter your password.");
	if (screenshot_path) {
		int rc = ring_polkit_ui_save_ppm(app.ui, screenshot_path);
		ring_polkit_ui_close(app.ui);
		if (rc != 0) {
			fprintf(stderr, "tam-ring-polkit: failed to write %s\n",
			        screenshot_path);
			return 1;
		}
		return 0;
	}
	int rc = run_until_quit();
	ring_polkit_ui_close(app.ui);
	return rc;
}

int main(int argc, char **argv)
{
	if (tam_install_guard("tam-ring-polkit") != 0)
		return 1;

	bool preview = false;
	const char *screenshot_path = NULL;
	for (int i = 1; i < argc; i++) {
		if (strcmp(argv[i], "--version") == 0) {
			printf("tam-ring-polkit %s\n", TAM_RING_VERSION);
			return 0;
		}
		if (strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
			usage(stdout);
			return 0;
		}
		if (strcmp(argv[i], "--preview") == 0) {
			preview = true;
			continue;
		}
		if (strcmp(argv[i], "--screenshot") == 0) {
			if (i + 1 >= argc || argv[i + 1][0] == '\0') {
				fprintf(stderr, "tam-ring-polkit: --screenshot needs a file\n");
				return 2;
			}
			screenshot_path = argv[++i];
			continue;
		}
		fprintf(stderr, "tam-ring-polkit: unknown option '%s'\n", argv[i]);
		usage(stderr);
		return 2;
	}

	if (atom_init() != 0) {
		fprintf(stderr, "tam-ring-polkit: atom_init failed: %s\n", atom_error());
		return 1;
	}
	ring_polkit_ui_init_theme();

	if (preview || screenshot_path) {
		int rc = run_preview(screenshot_path);
		atom_shutdown();
		return rc;
	}

	atom_keep_running_set(true);

	if (pipe(sig_pipe) == 0) {
		fcntl(sig_pipe[0], F_SETFD, FD_CLOEXEC);
		fcntl(sig_pipe[1], F_SETFD, FD_CLOEXEC);
		fcntl(sig_pipe[0], F_SETFL, O_NONBLOCK);
		fcntl(sig_pipe[1], F_SETFL, O_NONBLOCK);
		atom_loop_watch(atom_main_loop(), sig_pipe[0], ATOM_FD_READ,
		                on_signal_pipe, NULL);
		struct sigaction sa;
		memset(&sa, 0, sizeof sa);
		sa.sa_handler = on_exit_signal;
		sigaction(SIGINT, &sa, NULL);
		sigaction(SIGTERM, &sa, NULL);
	}

	struct agent_app app;
	memset(&app, 0, sizeof app);

	struct ring_polkit_dbus_cbs dbus_cbs = {
		.on_begin = on_dbus_begin,
		.on_cancel = on_dbus_cancel,
		.on_disconnect = on_dbus_disconnect,
	};
	app.dbus = ring_polkit_dbus_start(atom_main_loop(), &dbus_cbs, &app);
	if (!app.dbus) {
		fprintf(stderr, "tam-ring-polkit: failed to connect to system D-Bus\n");
		atom_shutdown();
		return 1;
	}

	int rc = run_until_quit();

	close_active_session(&app);
	ring_polkit_dbus_stop(app.dbus);
	if (sig_pipe[0] >= 0) {
		atom_loop_unwatch(atom_main_loop(), sig_pipe[0]);
		close(sig_pipe[0]);
		close(sig_pipe[1]);
	}
	atom_shutdown();
	return rc;
}
