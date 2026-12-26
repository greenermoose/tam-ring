/* SPDX-License-Identifier: GPL-3.0-or-later */
#include "polkit_dbus.h"

#include <dbus/dbus.h>
#include <errno.h>
#include <pwd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam_dbus.h>
#include <tam_watch.h>
#include <unistd.h>

#define POLKIT_BUS_NAME "org.freedesktop.PolicyKit1"
#define POLKIT_AUTH_PATH "/org/freedesktop/PolicyKit1/Authority"
#define POLKIT_AUTH_IFACE "org.freedesktop.PolicyKit1.Authority"
#define POLKIT_AGENT_IFACE "org.freedesktop.PolicyKit1.AuthenticationAgent"
#define POLKIT_ERR_CANCELLED "org.freedesktop.PolicyKit1.Error.Cancelled"

#define LOGIN1_BUS_NAME "org.freedesktop.login1"
#define LOGIN1_MGR_PATH "/org/freedesktop/login1"
#define LOGIN1_MGR_IFACE "org.freedesktop.login1.Manager"
#define LOGIN1_USER_IFACE "org.freedesktop.login1.User"
#define LOGIN1_SESSION_IFACE "org.freedesktop.login1.Session"
#define DBUS_PROPS_IFACE "org.freedesktop.DBus.Properties"

/* logind (or elogind) replaces the file named after the user ID here each time
 * the user's main session changes. polkitd takes that session from this file. */
#ifndef RING_LOGIND_USERS_DIR
#define RING_LOGIND_USERS_DIR "/run/systemd/users"
#endif

#define RING_POLKIT_QUEUE_MAX 32

struct pending_req {
	struct pending_req *next;
	struct ring_polkit_request pub;
	DBusMessage *call;
};

struct ring_polkit_dbus {
	tam_loop_t *loop;
	tam_dbus_t *bus;
	struct ring_polkit_dbus_cbs cbs;
	void *data;
	tam_dbus_id_t export_id;
	tam_dbus_id_t watch_id;
	tam_dbus_id_t reg_call_id; /* the session lookup or registration under way */
	tam_watch_t *watch;
	char *polkit_owner;
	char *session_id;
	bool registered;
	bool recheck; /* the user file changed during reg_call_id */
	bool stopping;
	struct pending_req *head;
	struct pending_req *tail;
	size_t queued;
};

static char *dup_str(const char *s)
{
	return strdup(s ? s : "");
}

static void free_pending(struct pending_req *p)
{
	if (!p)
		return;
	free(p->pub.action_id);
	free(p->pub.message);
	free(p->pub.icon_name);
	free(p->pub.detail_line);
	free(p->pub.cookie);
	for (size_t i = 0; i < p->pub.identity_count; i++) {
		free(p->pub.identities[i].username);
		free(p->pub.identities[i].display_name);
	}
	free(p->pub.identities);
	if (p->call)
		dbus_message_unref(p->call);
	free(p);
}

static const char *current_locale(void)
{
	const char *l = getenv("LC_ALL");
	if (!l || !*l)
		l = getenv("LC_MESSAGES");
	if (!l || !*l)
		l = getenv("LANG");
	return (l && *l) ? l : "C";
}

/* Read process start time from /proc/self/stat (field 22) for unix-process fallback. */
static uint64_t proc_start_time(void)
{
	FILE *fp = fopen("/proc/self/stat", "r");
	if (!fp)
		return 0;
	char buf[2048];
	size_t n = fread(buf, 1, sizeof(buf) - 1, fp);
	fclose(fp);
	buf[n] = '\0';
	char *rp = strrchr(buf, ')');
	if (!rp)
		return 0;
	const char *p = rp + 1;
	unsigned long long val = 0;
	/* Field 3 starts after ') ', so field 22 is the 20th token after ')'. */
	for (int field = 3; field <= 22; field++) {
		while (*p == ' ')
			p++;
		if (!*p)
			return 0;
		if (field == 22) {
			val = strtoull(p, NULL, 10);
			return (uint64_t)val;
		}
		while (*p && *p != ' ')
			p++;
	}
	return 0;
}

static bool append_subject(DBusMessageIter *iter, const char *session_id)
{
	DBusMessageIter st, dict, entry, var;
	if (!dbus_message_iter_open_container(iter, DBUS_TYPE_STRUCT, NULL, &st))
		return false;

	if (session_id && *session_id) {
		const char *kind = "unix-session";
		const char *key = "session-id";
		if (!dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &kind) ||
		    !dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "{sv}", &dict) ||
		    !dbus_message_iter_open_container(&dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry) ||
		    !dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &key) ||
		    !dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "s", &var) ||
		    !dbus_message_iter_append_basic(&var, DBUS_TYPE_STRING, &session_id) ||
		    !dbus_message_iter_close_container(&entry, &var) ||
		    !dbus_message_iter_close_container(&dict, &entry) ||
		    !dbus_message_iter_close_container(&st, &dict) ||
		    !dbus_message_iter_close_container(iter, &st))
			return false;
		return true;
	}

	const char *kind = "unix-process";
	const char *k_pid = "pid";
	const char *k_start = "start-time";
	const char *k_uid = "uid";
	dbus_uint32_t pid = (dbus_uint32_t)getpid();
	dbus_uint64_t start = proc_start_time();
	dbus_int32_t uid = (dbus_int32_t)getuid();

	if (!dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &kind) ||
	    !dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "{sv}", &dict))
		return false;

	if (!dbus_message_iter_open_container(&dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry) ||
	    !dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k_pid) ||
	    !dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "u", &var) ||
	    !dbus_message_iter_append_basic(&var, DBUS_TYPE_UINT32, &pid) ||
	    !dbus_message_iter_close_container(&entry, &var) ||
	    !dbus_message_iter_close_container(&dict, &entry))
		return false;

	if (!dbus_message_iter_open_container(&dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry) ||
	    !dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k_start) ||
	    !dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "t", &var) ||
	    !dbus_message_iter_append_basic(&var, DBUS_TYPE_UINT64, &start) ||
	    !dbus_message_iter_close_container(&entry, &var) ||
	    !dbus_message_iter_close_container(&dict, &entry))
		return false;

	if (!dbus_message_iter_open_container(&dict, DBUS_TYPE_DICT_ENTRY, NULL, &entry) ||
	    !dbus_message_iter_append_basic(&entry, DBUS_TYPE_STRING, &k_uid) ||
	    !dbus_message_iter_open_container(&entry, DBUS_TYPE_VARIANT, "i", &var) ||
	    !dbus_message_iter_append_basic(&var, DBUS_TYPE_INT32, &uid) ||
	    !dbus_message_iter_close_container(&entry, &var) ||
	    !dbus_message_iter_close_container(&dict, &entry))
		return false;

	return dbus_message_iter_close_container(&st, &dict) &&
	       dbus_message_iter_close_container(iter, &st);
}

static void resolve_session_and_register(struct ring_polkit_dbus *d);

/* Look again if the user file changed while the last lookup was running. */
static void registration_settled(struct ring_polkit_dbus *d)
{
	if (!d->recheck)
		return;
	d->recheck = false;
	resolve_session_and_register(d);
}

static void on_register_reply(enum tam_dbus_status status,
                              DBusMessage *reply, void *data)
{
	struct ring_polkit_dbus *d = data;
	d->reg_call_id = 0;
	if (status == TAM_DBUS_OK) {
		d->registered = true;
		fprintf(stderr, "tam-ring-polkit: registered agent (%s%s)\n",
		        d->session_id ? "session " : "unix-process",
		        d->session_id ? d->session_id : "");
	} else {
		const char *err = NULL;
		if (reply && dbus_message_get_type(reply) == DBUS_MESSAGE_TYPE_ERROR &&
		    !dbus_message_get_args(reply, NULL, DBUS_TYPE_STRING, &err,
		                           DBUS_TYPE_INVALID))
			err = dbus_message_get_error_name(reply);
		fprintf(stderr, "tam-ring-polkit: could not register for %s%s: %s\n",
		        d->session_id ? "session " : "unix-process",
		        d->session_id ? d->session_id : "",
		        err ? err : "no reply");
	}
	registration_settled(d);
}

static void send_register(struct ring_polkit_dbus *d)
{
	if (!d->bus || d->stopping || !d->polkit_owner || !*d->polkit_owner)
		return;
	if (d->reg_call_id) {
		tam_dbus_cancel(d->bus, d->reg_call_id);
		d->reg_call_id = 0;
	}
	DBusMessage *msg = dbus_message_new_method_call(
		POLKIT_BUS_NAME, POLKIT_AUTH_PATH, POLKIT_AUTH_IFACE,
		"RegisterAuthenticationAgent");
	if (!msg)
		return;
	DBusMessageIter iter;
	dbus_message_iter_init_append(msg, &iter);
	const char *locale = current_locale();
	const char *obj_path = RING_POLKIT_OBJECT_PATH;
	if (append_subject(&iter, d->session_id) &&
	    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &locale) &&
	    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &obj_path)) {
		d->reg_call_id = tam_dbus_call(d->bus, msg, "", d->polkit_owner,
		                               5000, on_register_reply, d);
	}
	dbus_message_unref(msg);
}

/* Register for session `sid`, or for the last known one when sid is NULL. An
 * agent already registered there stays as it is. polkitd refuses to
 * unregister a session the agent has left, so an older registration stays
 * until the bus connection closes. */
static void register_for(struct ring_polkit_dbus *d, const char *sid)
{
	if (d->registered &&
	    (!sid || (d->session_id && strcmp(sid, d->session_id) == 0))) {
		registration_settled(d);
		return;
	}
	if (sid) {
		char *copy = strdup(sid);
		if (copy) {
			free(d->session_id);
			d->session_id = copy;
		}
	}
	d->registered = false;
	send_register(d);
}

static void on_user_display_reply(enum tam_dbus_status status,
                                  DBusMessage *reply, void *data)
{
	struct ring_polkit_dbus *d = data;
	d->reg_call_id = 0;
	const char *found = NULL;
	if (status == TAM_DBUS_OK && reply) {
		DBusMessageIter iter, var, st;
		if (dbus_message_iter_init(reply, &iter) &&
		    dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_VARIANT) {
			dbus_message_iter_recurse(&iter, &var);
			if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_STRUCT) {
				dbus_message_iter_recurse(&var, &st);
				if (dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_STRING) {
					const char *sid = NULL;
					dbus_message_iter_get_basic(&st, &sid);
					if (sid && *sid)
						found = sid;
				}
			}
		}
	}
	register_for(d, found);
}

static void on_get_user_reply(enum tam_dbus_status status,
                              DBusMessage *reply, void *data)
{
	struct ring_polkit_dbus *d = data;
	d->reg_call_id = 0;
	const char *user_path = NULL;
	if (status == TAM_DBUS_OK && reply &&
	    dbus_message_get_args(reply, NULL, DBUS_TYPE_OBJECT_PATH, &user_path,
	                          DBUS_TYPE_INVALID) &&
	    user_path && *user_path) {
		DBusMessage *msg = dbus_message_new_method_call(
			LOGIN1_BUS_NAME, user_path, DBUS_PROPS_IFACE, "Get");
		if (msg) {
			const char *iface = LOGIN1_USER_IFACE;
			const char *prop = "Display";
			if (dbus_message_append_args(msg,
			        DBUS_TYPE_STRING, &iface,
			        DBUS_TYPE_STRING, &prop,
			        DBUS_TYPE_INVALID)) {
				d->reg_call_id = tam_dbus_call(d->bus, msg, "v", NULL,
				                               3000, on_user_display_reply, d);
			}
			dbus_message_unref(msg);
			if (d->reg_call_id)
				return;
		}
	}
	register_for(d, NULL);
}

static void on_session_id_reply(enum tam_dbus_status status,
                                DBusMessage *reply, void *data)
{
	struct ring_polkit_dbus *d = data;
	d->reg_call_id = 0;
	if (status == TAM_DBUS_OK && reply) {
		DBusMessageIter iter, var;
		if (dbus_message_iter_init(reply, &iter) &&
		    dbus_message_iter_get_arg_type(&iter) == DBUS_TYPE_VARIANT) {
			dbus_message_iter_recurse(&iter, &var);
			if (dbus_message_iter_get_arg_type(&var) == DBUS_TYPE_STRING) {
				const char *sid = NULL;
				dbus_message_iter_get_basic(&var, &sid);
				if (sid && *sid) {
					register_for(d, sid);
					return;
				}
			}
		}
	}
	/* Fallback: ask logind for the user's graphical Display session. */
	DBusMessage *msg = dbus_message_new_method_call(
		LOGIN1_BUS_NAME, LOGIN1_MGR_PATH, LOGIN1_MGR_IFACE, "GetUser");
	if (msg) {
		dbus_uint32_t uid = (dbus_uint32_t)getuid();
		if (dbus_message_append_args(msg, DBUS_TYPE_UINT32, &uid,
		                             DBUS_TYPE_INVALID)) {
			d->reg_call_id = tam_dbus_call(d->bus, msg, "o", NULL, 3000,
			                               on_get_user_reply, d);
		}
		dbus_message_unref(msg);
		if (d->reg_call_id)
			return;
	}
	register_for(d, NULL);
}

static void on_session_by_pid_reply(enum tam_dbus_status status,
                                    DBusMessage *reply, void *data)
{
	struct ring_polkit_dbus *d = data;
	d->reg_call_id = 0;
	const char *sess_path = NULL;
	if (status == TAM_DBUS_OK && reply &&
	    dbus_message_get_args(reply, NULL, DBUS_TYPE_OBJECT_PATH, &sess_path,
	                          DBUS_TYPE_INVALID) &&
	    sess_path && *sess_path) {
		DBusMessage *msg = dbus_message_new_method_call(
			LOGIN1_BUS_NAME, sess_path, DBUS_PROPS_IFACE, "Get");
		if (msg) {
			const char *iface = LOGIN1_SESSION_IFACE;
			const char *prop = "Id";
			if (dbus_message_append_args(msg,
			        DBUS_TYPE_STRING, &iface,
			        DBUS_TYPE_STRING, &prop,
			        DBUS_TYPE_INVALID)) {
				d->reg_call_id = tam_dbus_call(d->bus, msg, "v", NULL,
				                               3000, on_session_id_reply, d);
			}
			dbus_message_unref(msg);
			if (d->reg_call_id)
				return;
		}
	}
	/* Not inside a login session scope (typical for systemd --user): query User.Display. */
	on_session_id_reply(TAM_DBUS_REMOTE_ERROR, NULL, d);
}

static void resolve_session_and_register(struct ring_polkit_dbus *d)
{
	if (!d->bus || d->stopping)
		return;
	/* The environment names the session at start, so it counts only once. */
	const char *env_sid = getenv("XDG_SESSION_ID");
	if (!d->session_id && env_sid && *env_sid) {
		register_for(d, env_sid);
		return;
	}
	DBusMessage *msg = dbus_message_new_method_call(
		LOGIN1_BUS_NAME, LOGIN1_MGR_PATH, LOGIN1_MGR_IFACE,
		"GetSessionByPID");
	if (msg) {
		dbus_uint32_t pid = (dbus_uint32_t)getpid();
		if (dbus_message_append_args(msg, DBUS_TYPE_UINT32, &pid,
		                             DBUS_TYPE_INVALID)) {
			d->reg_call_id = tam_dbus_call(d->bus, msg, "o", NULL, 3000,
			                               on_session_by_pid_reply, d);
		}
		dbus_message_unref(msg);
		if (d->reg_call_id)
			return;
	}
	register_for(d, NULL);
}

/* The user's sessions changed. Without this the agent would stay with a
 * session that has ended, and no prompt would appear. */
static void on_user_file(int id, unsigned events, void *data)
{
	(void)id;
	(void)events;
	struct ring_polkit_dbus *d = data;
	if (!d->polkit_owner || d->stopping)
		return;
	if (d->reg_call_id)
		d->recheck = true;
	else
		resolve_session_and_register(d);
}

static void watch_sessions(struct ring_polkit_dbus *d)
{
	char path[sizeof RING_LOGIND_USERS_DIR + 16];
	snprintf(path, sizeof path, "%s/%u", RING_LOGIND_USERS_DIR,
	         (unsigned)getuid());
	d->watch = tam_watch_new(d->loop, 1);
	if (!d->watch || tam_watch_add_file(d->watch, path, on_user_file, d) < 0)
		fprintf(stderr, "tam-ring-polkit: cannot follow login sessions (%s: %s)\n",
		        path, strerror(errno));
}

static void on_polkit_owner(const char *owner, void *data)
{
	struct ring_polkit_dbus *d = data;
	free(d->polkit_owner);
	d->polkit_owner = (owner && *owner) ? strdup(owner) : NULL;
	d->registered = false;
	d->recheck = false;
	if (d->reg_call_id) {
		tam_dbus_cancel(d->bus, d->reg_call_id);
		d->reg_call_id = 0;
	}
	if (d->polkit_owner && !d->stopping)
		resolve_session_and_register(d);
}

static char *format_display_name(const struct passwd *pw)
{
	if (!pw)
		return NULL;
	if (pw->pw_gecos && *pw->pw_gecos) {
		size_t gecos_len = strcspn(pw->pw_gecos, ",");
		if (gecos_len > 0 &&
		    (gecos_len != strlen(pw->pw_name) ||
		     strncmp(pw->pw_gecos, pw->pw_name, gecos_len) != 0)) {
			size_t n = gecos_len + strlen(pw->pw_name) + 4;
			char *out = malloc(n);
			if (out) {
				snprintf(out, n, "%.*s (%s)", (int)gecos_len,
				         pw->pw_gecos, pw->pw_name);
				return out;
			}
		}
	}
	return dup_str(pw->pw_name);
}

static bool parse_begin_auth(DBusMessage *msg, struct pending_req *out)
{
	DBusMessageIter iter;
	if (!dbus_message_iter_init(msg, &iter))
		return false;

	/* 1. action_id (s) */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
		return false;
	const char *s = NULL;
	dbus_message_iter_get_basic(&iter, &s);
	out->pub.action_id = dup_str(s);
	if (!dbus_message_iter_next(&iter))
		return false;

	/* 2. message (s) */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
		return false;
	dbus_message_iter_get_basic(&iter, &s);
	out->pub.message = dup_str(s);
	if (!dbus_message_iter_next(&iter))
		return false;

	/* 3. icon_name (s) */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
		return false;
	dbus_message_iter_get_basic(&iter, &s);
	out->pub.icon_name = dup_str(s);
	if (!dbus_message_iter_next(&iter))
		return false;

	/* 4. details (a{ss}) - extract command_line if present */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_ARRAY)
		return false;
	const char *cmd_line = NULL;
	DBusMessageIter dict;
	dbus_message_iter_recurse(&iter, &dict);
	while (dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY) {
		DBusMessageIter entry;
		dbus_message_iter_recurse(&dict, &entry);
		const char *k = NULL, *v = NULL;
		if (dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_STRING) {
			dbus_message_iter_get_basic(&entry, &k);
			if (dbus_message_iter_next(&entry) &&
			    dbus_message_iter_get_arg_type(&entry) == DBUS_TYPE_STRING) {
				dbus_message_iter_get_basic(&entry, &v);
				if (k && v && strcmp(k, "command_line") == 0)
					cmd_line = v;
			}
		}
		dbus_message_iter_next(&dict);
	}
	if (cmd_line && *cmd_line) {
		size_t n = strlen(out->pub.action_id) + strlen(cmd_line) + 6;
		out->pub.detail_line = malloc(n);
		if (out->pub.detail_line)
			snprintf(out->pub.detail_line, n, "%s — %s",
			         out->pub.action_id, cmd_line);
	} else if (out->pub.action_id && *out->pub.action_id) {
		out->pub.detail_line = dup_str(out->pub.action_id);
	}
	if (!dbus_message_iter_next(&iter))
		return false;

	/* 5. cookie (s) */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_STRING)
		return false;
	dbus_message_iter_get_basic(&iter, &s);
	if (!s || !*s)
		return false;
	out->pub.cookie = dup_str(s);
	if (!dbus_message_iter_next(&iter))
		return false;

	/* 6. identities (a(sa{sv})) */
	if (dbus_message_iter_get_arg_type(&iter) != DBUS_TYPE_ARRAY)
		return false;
	DBusMessageIter arr;
	dbus_message_iter_recurse(&iter, &arr);
	size_t cap = 0;
	while (dbus_message_iter_get_arg_type(&arr) == DBUS_TYPE_STRUCT) {
		DBusMessageIter st, id_dict;
		dbus_message_iter_recurse(&arr, &st);
		const char *kind = NULL;
		if (dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_STRING) {
			dbus_message_iter_get_basic(&st, &kind);
		}
		if (kind && strcmp(kind, "unix-user") == 0 &&
		    dbus_message_iter_next(&st) &&
		    dbus_message_iter_get_arg_type(&st) == DBUS_TYPE_ARRAY) {
			dbus_message_iter_recurse(&st, &id_dict);
			while (dbus_message_iter_get_arg_type(&id_dict) == DBUS_TYPE_DICT_ENTRY) {
				DBusMessageIter e, v;
				dbus_message_iter_recurse(&id_dict, &e);
				const char *k = NULL;
				if (dbus_message_iter_get_arg_type(&e) == DBUS_TYPE_STRING) {
					dbus_message_iter_get_basic(&e, &k);
					if (k && strcmp(k, "uid") == 0 &&
					    dbus_message_iter_next(&e) &&
					    dbus_message_iter_get_arg_type(&e) == DBUS_TYPE_VARIANT) {
						dbus_message_iter_recurse(&e, &v);
						if (dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_UINT32) {
							dbus_uint32_t uid = 0;
							dbus_message_iter_get_basic(&v, &uid);
							struct passwd *pw = getpwuid((uid_t)uid);
							if (pw && pw->pw_name) {
								if (out->pub.identity_count == cap) {
									size_t ncap = cap ? cap * 2 : 4;
									struct ring_polkit_identity *ni = realloc(
										out->pub.identities, ncap * sizeof(*ni));
									if (!ni)
										return false;
									out->pub.identities = ni;
									cap = ncap;
								}
								struct ring_polkit_identity *id =
									&out->pub.identities[out->pub.identity_count++];
								id->username = dup_str(pw->pw_name);
								id->display_name = format_display_name(pw);
								id->uid = uid;
							}
						}
					}
				}
				dbus_message_iter_next(&id_dict);
			}
		}
		dbus_message_iter_next(&arr);
	}
	return out->pub.identity_count > 0;
}

static void send_error_reply(struct ring_polkit_dbus *d, DBusMessage *call,
                             const char *err_name, const char *err_msg)
{
	if (!d->bus || !call || dbus_message_get_no_reply(call))
		return;
	DBusMessage *reply = dbus_message_new_error(
		call, err_name, err_msg ? err_msg : "Authentication cancelled");
	if (reply) {
		tam_dbus_send(d->bus, reply);
		dbus_message_unref(reply);
	}
}

static bool on_agent_method(DBusMessage *method, void *data)
{
	struct ring_polkit_dbus *d = data;

	if (dbus_message_is_method_call(method, POLKIT_AGENT_IFACE,
	                                "BeginAuthentication")) {
		if (d->queued >= RING_POLKIT_QUEUE_MAX) {
			send_error_reply(d, method, POLKIT_ERR_CANCELLED,
			                 "Too many pending authentication requests");
			return true;
		}
		struct pending_req *req = calloc(1, sizeof *req);
		if (!req || !parse_begin_auth(method, req)) {
			free_pending(req);
			send_error_reply(d, method, POLKIT_ERR_CANCELLED,
			                 "Invalid authentication request");
			return true;
		}
		req->call = dbus_message_ref(method);
		bool was_empty = (d->head == NULL);
		if (d->tail)
			d->tail->next = req;
		else
			d->head = req;
		d->tail = req;
		d->queued++;

		if (was_empty && d->cbs.on_begin)
			d->cbs.on_begin(&req->pub, d->data);
		return true;
	}

	if (dbus_message_is_method_call(method, POLKIT_AGENT_IFACE,
	                                "CancelAuthentication")) {
		const char *cookie = NULL;
		dbus_message_get_args(method, NULL, DBUS_TYPE_STRING, &cookie,
		                      DBUS_TYPE_INVALID);
		if (!dbus_message_get_no_reply(method)) {
			DBusMessage *ok = dbus_message_new_method_return(method);
			if (ok) {
				tam_dbus_send(d->bus, ok);
				dbus_message_unref(ok);
			}
		}
		if (!cookie || !*cookie)
			return true;

		struct pending_req **link = &d->head;
		struct pending_req *prev = NULL;
		while (*link) {
			struct pending_req *cur = *link;
			if (strcmp(cur->pub.cookie, cookie) == 0) {
				bool is_active = (cur == d->head);
				*link = cur->next;
				if (d->tail == cur)
					d->tail = prev;
				d->queued--;

				if (is_active && d->cbs.on_cancel)
					d->cbs.on_cancel(cookie, d->data);
				send_error_reply(d, cur->call, POLKIT_ERR_CANCELLED,
				                 "Authentication cancelled by polkitd");
				free_pending(cur);

				if (is_active && d->head && d->cbs.on_begin)
					d->cbs.on_begin(&d->head->pub, d->data);
				break;
			}
			prev = cur;
			link = &cur->next;
		}
		return true;
	}

	return false;
}

static void on_bus_disconnect(void *data)
{
	struct ring_polkit_dbus *d = data;
	d->registered = false;
	if (!d->stopping && d->cbs.on_disconnect)
		d->cbs.on_disconnect(d->data);
}

struct ring_polkit_dbus *ring_polkit_dbus_start(
	tam_loop_t *loop,
	const struct ring_polkit_dbus_cbs *cbs,
	void *data)
{
	if (!loop || !cbs)
		return NULL;
	struct ring_polkit_dbus *d = calloc(1, sizeof *d);
	if (!d)
		return NULL;
	d->loop = loop;
	d->cbs = *cbs;
	d->data = data;

	d->bus = tam_dbus_open(loop, DBUS_BUS_SYSTEM, on_bus_disconnect, d);
	if (!d->bus) {
		free(d);
		return NULL;
	}
	watch_sessions(d);
	d->export_id = tam_dbus_export_async(d->bus, RING_POLKIT_OBJECT_PATH,
	                                     on_agent_method, d);
	d->watch_id = tam_dbus_watch_name(d->bus, POLKIT_BUS_NAME,
	                                  on_polkit_owner, d);
	if (!d->export_id || !d->watch_id) {
		ring_polkit_dbus_stop(d);
		return NULL;
	}
	return d;
}

void ring_polkit_dbus_finish(struct ring_polkit_dbus *d,
                             const char *cookie,
                             bool authorized,
                             const char *error_message)
{
	if (!d || !cookie || !d->head)
		return;
	if (strcmp(d->head->pub.cookie, cookie) != 0)
		return;

	struct pending_req *cur = d->head;
	d->head = cur->next;
	if (!d->head)
		d->tail = NULL;
	d->queued--;

	if (d->bus && cur->call && !dbus_message_get_no_reply(cur->call)) {
		if (authorized) {
			DBusMessage *ok = dbus_message_new_method_return(cur->call);
			if (ok) {
				tam_dbus_send(d->bus, ok);
				dbus_message_unref(ok);
			}
		} else {
			send_error_reply(d, cur->call, POLKIT_ERR_CANCELLED,
			                 error_message ? error_message : "Authentication cancelled");
		}
	}
	free_pending(cur);

	if (!d->stopping && d->head && d->cbs.on_begin)
		d->cbs.on_begin(&d->head->pub, d->data);
}

void ring_polkit_dbus_stop(struct ring_polkit_dbus *d)
{
	if (!d)
		return;
	d->stopping = true;
	tam_watch_free(d->watch);
	d->watch = NULL;

	while (d->head) {
		struct pending_req *cur = d->head;
		d->head = cur->next;
		send_error_reply(d, cur->call, POLKIT_ERR_CANCELLED,
		                 "Authentication agent shutting down");
		free_pending(cur);
	}
	d->tail = NULL;
	d->queued = 0;

	if (d->bus && d->registered) {
		DBusMessage *msg = dbus_message_new_method_call(
			POLKIT_BUS_NAME, POLKIT_AUTH_PATH, POLKIT_AUTH_IFACE,
			"UnregisterAuthenticationAgent");
		if (msg) {
			DBusMessageIter iter;
			dbus_message_iter_init_append(msg, &iter);
			const char *obj_path = RING_POLKIT_OBJECT_PATH;
			if (append_subject(&iter, d->session_id) &&
			    dbus_message_iter_append_basic(&iter, DBUS_TYPE_STRING, &obj_path)) {
				tam_dbus_send(d->bus, msg);
			}
			dbus_message_unref(msg);
		}
	}

	if (d->bus) {
		tam_dbus_close(d->bus);
		d->bus = NULL;
	}
	free(d->polkit_owner);
	free(d->session_id);
	free(d);
}
