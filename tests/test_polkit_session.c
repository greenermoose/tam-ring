/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * The polkit agent follows the user's main login session.
 *
 * Runs on a private bus (tests/polkit_session.sh) with a stand-in logind and
 * polkitd. As the real logind does, the stand-in renames a new user file into
 * RING_LOGIND_USERS_DIR each time the main session changes, and sends no
 * D-Bus signal.
 */
#include "check.h"
#include "polkit_dbus.h"

#include <stdlib.h>
#include <string.h>
#include <tam_dbus.h>
#include <tam_watch.h>
#include <unistd.h>

#define DEADLINE_MS 3000

static tam_loop_t *loop;
static tam_dbus_t *mock;
static tam_watch_t *watch;
static char user_file[256];
static const char *display = "";  /* logind's User.Display */
static char seen[256];            /* sessions registered, in order */
static DBusMessage *held;         /* a registration left unanswered */
static bool hold_next;
static bool late;

static void reply_empty(DBusMessage *call)
{
	DBusMessage *r = dbus_message_new_method_return(call);
	tam_dbus_send(mock, r);
	dbus_message_unref(r);
}

static void write_user_file(void)
{
	char tmp[300];
	snprintf(tmp, sizeof tmp, "%s.new", user_file);
	FILE *f = fopen(tmp, "w");
	CHECK(f != NULL);
	if (!f)
		return;
	fprintf(f, "DISPLAY=%s\n", display);
	fclose(f);
	CHECK(rename(tmp, user_file) == 0);
}

static void set_display(const char *id)
{
	display = id;
	write_user_file();
}

static DBusMessage *on_manager(DBusMessage *m, void *data)
{
	(void)data;
	if (strcmp(dbus_message_get_member(m), "GetUser") == 0) {
		const char *path = "/org/freedesktop/login1/user/self";
		DBusMessage *r = dbus_message_new_method_return(m);
		dbus_message_append_args(r, DBUS_TYPE_OBJECT_PATH, &path,
		                         DBUS_TYPE_INVALID);
		return r;
	}
	/* GetSessionByPID: the agent runs under the user's service manager. */
	return dbus_message_new_error(m, "org.freedesktop.login1.NoSessionForPID",
	                              "no session");
}

static DBusMessage *on_user(DBusMessage *m, void *data)
{
	(void)data;
	const char *path = "/";
	DBusMessage *r = dbus_message_new_method_return(m);
	DBusMessageIter it, var, st;
	dbus_message_iter_init_append(r, &it);
	dbus_message_iter_open_container(&it, DBUS_TYPE_VARIANT, "(so)", &var);
	dbus_message_iter_open_container(&var, DBUS_TYPE_STRUCT, NULL, &st);
	dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &display);
	dbus_message_iter_append_basic(&st, DBUS_TYPE_OBJECT_PATH, &path);
	dbus_message_iter_close_container(&var, &st);
	dbus_message_iter_close_container(&it, &var);
	return r;
}

/* Subject ("unix-session", {"session-id": <id>}); "process" otherwise. */
static const char *subject_id(DBusMessage *m)
{
	DBusMessageIter it, st, dict, entry, var;
	const char *kind = "", *id = "process";
	dbus_message_iter_init(m, &it);
	dbus_message_iter_recurse(&it, &st);
	dbus_message_iter_get_basic(&st, &kind);
	if (strcmp(kind, "unix-session") != 0)
		return id;
	dbus_message_iter_next(&st);
	dbus_message_iter_recurse(&st, &dict);
	dbus_message_iter_recurse(&dict, &entry);
	dbus_message_iter_next(&entry);
	dbus_message_iter_recurse(&entry, &var);
	dbus_message_iter_get_basic(&var, &id);
	return id;
}

static bool on_authority(DBusMessage *m, void *data)
{
	(void)data;
	if (strcmp(dbus_message_get_member(m), "RegisterAuthenticationAgent") != 0)
		return false;
	size_t n = strlen(seen);
	snprintf(seen + n, sizeof seen - n, "%s%s", n ? " " : "", subject_id(m));
	if (hold_next) {
		hold_next = false;
		held = dbus_message_ref(m);
	} else {
		reply_empty(m);
	}
	return true;
}

/* The agent watches the same file, so it has seen this change too. */
static void on_user_file(int id, unsigned events, void *data)
{
	(void)id, (void)events, (void)data;
	if (!held)
		return;
	reply_empty(held);
	dbus_message_unref(held);
	held = NULL;
}

static bool on_deadline(void *data)
{
	(void)data;
	late = true;
	return false;
}

/* Run the loop until the registrations so far read exactly `want`. The first
 * failure ends the waiting, so a broken agent fails after one deadline. */
static void expect(const char *want)
{
	if (failures)
		return;
	late = false;
	int timer = tam_loop_timer(loop, DEADLINE_MS, on_deadline, NULL);
	while (!late && strcmp(seen, want) != 0 && strlen(seen) <= strlen(want))
		tam_loop_iterate(loop, -1);
	if (!late)
		tam_loop_timer_cancel(loop, timer);
	if (strcmp(seen, want) != 0) {
		fprintf(stderr, "registered for \"%s\", expected \"%s\"\n", seen, want);
		failures++;
	}
}

static void on_name(enum tam_dbus_status status, DBusMessage *reply, void *data)
{
	(void)reply;
	CHECK(status == TAM_DBUS_OK);
	*(bool *)data = true;
}

static void bus_name(const char *method, const char *name)
{
	DBusMessage *m = dbus_message_new_method_call(
		DBUS_SERVICE_DBUS, DBUS_PATH_DBUS, DBUS_INTERFACE_DBUS, method);
	dbus_uint32_t flags = DBUS_NAME_FLAG_DO_NOT_QUEUE;
	bool done = false;
	dbus_message_append_args(m, DBUS_TYPE_STRING, &name, DBUS_TYPE_INVALID);
	if (strcmp(method, "RequestName") == 0)
		dbus_message_append_args(m, DBUS_TYPE_UINT32, &flags,
		                         DBUS_TYPE_INVALID);
	CHECK(tam_dbus_call(mock, m, "u", NULL, DEADLINE_MS, on_name, &done) != 0);
	dbus_message_unref(m);
	while (!done)
		tam_loop_iterate(loop, -1);
}

static void on_begin(const struct ring_polkit_request *req, void *data)
{
	(void)req, (void)data;
}

static void on_cookie(const char *cookie, void *data)
{
	(void)cookie, (void)data;
}

static void on_lost(void *data)
{
	(void)data;
	CHECK(!"the bus disconnected");
}

int main(void)
{
	unsetenv("XDG_SESSION_ID");
	snprintf(user_file, sizeof user_file, "%s/%u", RING_LOGIND_USERS_DIR,
	         (unsigned)getuid());
	loop = tam_loop_new();
	mock = tam_dbus_open(loop, DBUS_BUS_SYSTEM, on_lost, NULL);
	watch = tam_watch_new(loop, 0);
	if (!mock || !watch) {
		fprintf(stderr, "no private bus or file watch\n");
		return 1;
	}
	CHECK(tam_dbus_export(mock, "/org/freedesktop/login1", on_manager, NULL));
	CHECK(tam_dbus_export(mock, "/org/freedesktop/login1/user/self",
	                      on_user, NULL));
	CHECK(tam_dbus_export_async(mock, "/org/freedesktop/PolicyKit1/Authority",
	                            on_authority, NULL));
	bus_name("RequestName", "org.freedesktop.login1");
	bus_name("RequestName", "org.freedesktop.PolicyKit1");
	set_display("3");

	struct ring_polkit_dbus_cbs cbs = {
		.on_begin = on_begin, .on_cancel = on_cookie, .on_disconnect = on_lost,
	};
	struct ring_polkit_dbus *agent = ring_polkit_dbus_start(loop, &cbs, NULL);
	CHECK(agent != NULL);
	if (!agent)
		return finish("test_polkit_session");
	expect("3");

	/* The session the agent started in ends; another becomes the main one. */
	set_display("4");
	expect("3 4");

	/* Other changes to the user file do not register again. */
	set_display("4");
	set_display("5");
	expect("3 4 5");

	/* No session is left, then the user logs in again. */
	set_display("");
	set_display("6");
	expect("3 4 5 6");

	/* The session changes again before polkitd has answered. */
	CHECK(tam_watch_add_file(watch, user_file, on_user_file, NULL) > 0);
	hold_next = true;
	set_display("7");
	expect("3 4 5 6 7");
	set_display("8");
	expect("3 4 5 6 7 8");

	/* polkitd restarts and has forgotten the agent. */
	bus_name("ReleaseName", "org.freedesktop.PolicyKit1");
	bus_name("RequestName", "org.freedesktop.PolicyKit1");
	expect("3 4 5 6 7 8 8");

	ring_polkit_dbus_stop(agent);
	if (held)
		dbus_message_unref(held);
	tam_watch_free(watch);
	tam_dbus_close(mock);
	tam_loop_free(loop);
	return finish("test_polkit_session");
}
