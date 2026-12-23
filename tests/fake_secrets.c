/*
 * A fake Secret Service (org.freedesktop.secrets) that misbehaves on request,
 * to learn what a browser does to saved logins. FOR TESTS ONLY: it keeps
 * secrets unencrypted in STATE.
 *
 *   fake_secrets MODE STATE     run on the session bus; log calls to stderr
 *
 * Modes: ok, locked (unlocks when prompted), cancel (the prompt is cancelled),
 * hang (the prompt is never answered), late (unlocks after 12 s), die-prompt
 * (exits while the prompt is open), slow (the first answer and the secret each
 * take 2 s), slower (the same, 5 s), locked-empty (locked, but a search
 * finds nothing), error (reading a secret fails), noreply (reading a secret is
 * never answered), die-search and die-read (exit instead of answering),
 * nocollection (there is no default collection).
 */
#include <dbus/dbus.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#define ROOT "/org/freedesktop/secrets"
#define COLL ROOT "/collection/login"
#define ALIAS ROOT "/aliases/default"
#define PROMPT ROOT "/prompt/p1"
#define SESSION ROOT "/session/s1"
#define SVC "org.freedesktop.Secret.Service"
#define COL "org.freedesktop.Secret.Collection"
#define ITM "org.freedesktop.Secret.Item"
#define PROPS "org.freedesktop.DBus.Properties"

enum { ITEMS = 16, ATTRS = 8, TEXT = 256 };

struct item {
	int used, nattr;
	char key[ATTRS][TEXT], value[ATTRS][TEXT], label[TEXT], type[TEXT];
	unsigned char secret[TEXT];
	int len;
};

static struct item items[ITEMS];
static const char *mode, *state;
static int locked;
static char asked[ITEMS][TEXT]; /* what the last Unlock named */
static int nasked;
static struct timespec started;

static int is(const char *name) { return strcmp(mode, name) == 0; }

static void say(const char *fmt, ...)
{
	struct timespec now;
	va_list ap;

	clock_gettime(CLOCK_MONOTONIC, &now);
	fprintf(stderr, "%6ld ms  ", (now.tv_sec - started.tv_sec) * 1000 +
		(now.tv_nsec - started.tv_nsec) / 1000000);
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	va_end(ap);
	fputc('\n', stderr);
}

static void delay(void) { sleep(is("slow") ? 2 : is("slower") ? 5 : 0); }

static void copy(char *to, const char *from) { snprintf(to, TEXT, "%s", from); }

static void load(void)
{
	FILE *f = fopen(state, "rb");

	if (f) {
		if (fread(items, sizeof items, 1, f) != 1)
			memset(items, 0, sizeof items);
		fclose(f);
	}
}

static void save(void)
{
	FILE *f = fopen(state, "wb");

	if (!f || fwrite(items, sizeof items, 1, f) != 1 || fclose(f) != 0) {
		perror(state);
		exit(1);
	}
}

static void item_path(int i, char *out) { snprintf(out, TEXT, COLL "/%d", i); }

static int item_at(const char *path)
{
	char p[TEXT];

	for (int i = 0; i < ITEMS; i++) {
		item_path(i, p);
		if (items[i].used && strcmp(p, path) == 0)
			return i;
	}
	return -1;
}

/* Read a{ss} at it. */
static int read_attrs(DBusMessageIter *it, char key[][TEXT], char value[][TEXT])
{
	DBusMessageIter dict, entry;
	int n = 0;

	dbus_message_iter_recurse(it, &dict);
	for (; dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY && n < ATTRS;
	     dbus_message_iter_next(&dict)) {
		const char *s;

		dbus_message_iter_recurse(&dict, &entry);
		dbus_message_iter_get_basic(&entry, &s);
		copy(key[n], s);
		dbus_message_iter_next(&entry);
		dbus_message_iter_get_basic(&entry, &s);
		copy(value[n++], s);
	}
	return n;
}

static int matches(const struct item *m, int n, char key[][TEXT], char value[][TEXT])
{
	for (int i = 0; i < n; i++) {
		int found = 0;

		for (int j = 0; j < m->nattr; j++)
			found |= !strcmp(key[i], m->key[j]) && !strcmp(value[i], m->value[j]);
		if (!found)
			return 0;
	}
	return m->used;
}

static void append_paths(DBusMessageIter *out, const int *pick)
{
	DBusMessageIter a;
	char p[TEXT];
	const char *s = p;

	dbus_message_iter_open_container(out, DBUS_TYPE_ARRAY, "o", &a);
	for (int i = 0; pick && i < ITEMS; i++)
		if (pick[i]) {
			item_path(i, p);
			dbus_message_iter_append_basic(&a, DBUS_TYPE_OBJECT_PATH, &s);
		}
	dbus_message_iter_close_container(out, &a);
}

/* Append the (oayays) secret of m. */
static void append_secret(DBusMessageIter *out, const struct item *m)
{
	DBusMessageIter st, a;
	const char *session = SESSION, *type = m->type;
	const unsigned char *bytes = m->secret;

	dbus_message_iter_open_container(out, DBUS_TYPE_STRUCT, NULL, &st);
	dbus_message_iter_append_basic(&st, DBUS_TYPE_OBJECT_PATH, &session);
	dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "y", &a);
	dbus_message_iter_close_container(&st, &a);
	dbus_message_iter_open_container(&st, DBUS_TYPE_ARRAY, "y", &a);
	dbus_message_iter_append_fixed_array(&a, DBUS_TYPE_BYTE, &bytes, m->len);
	dbus_message_iter_close_container(&st, &a);
	dbus_message_iter_append_basic(&st, DBUS_TYPE_STRING, &type);
	dbus_message_iter_close_container(out, &st);
}

static void append_variant(DBusMessageIter *out, int type, const void *value)
{
	char sig[2] = { (char)type, 0 };
	DBusMessageIter v;

	dbus_message_iter_open_container(out, DBUS_TYPE_VARIANT, sig, &v);
	dbus_message_iter_append_basic(&v, type, value);
	dbus_message_iter_close_container(out, &v);
}

/* Append property name of the object at path, as a variant; 0 if unknown. */
static int append_property(DBusMessageIter *out, const char *path, const char *name)
{
	int i = item_at(path), all[ITEMS];
	dbus_uint64_t when = 1;
	dbus_bool_t lock = locked;
	const char *label = i >= 0 ? items[i].label : "Login";
	DBusMessageIter v, a, e;

	if (!strcmp(name, "Locked"))
		append_variant(out, DBUS_TYPE_BOOLEAN, &lock);
	else if (!strcmp(name, "Label"))
		append_variant(out, DBUS_TYPE_STRING, &label);
	else if (!strcmp(name, "Created") || !strcmp(name, "Modified"))
		append_variant(out, DBUS_TYPE_UINT64, &when);
	else if (!strcmp(name, "Items")) {
		for (int j = 0; j < ITEMS; j++)
			all[j] = items[j].used;
		dbus_message_iter_open_container(out, DBUS_TYPE_VARIANT, "ao", &v);
		append_paths(&v, all);
		dbus_message_iter_close_container(out, &v);
	} else if (!strcmp(name, "Collections")) {
		const char *c = COLL;

		dbus_message_iter_open_container(out, DBUS_TYPE_VARIANT, "ao", &v);
		dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "o", &a);
		if (!is("nocollection"))
			dbus_message_iter_append_basic(&a, DBUS_TYPE_OBJECT_PATH, &c);
		dbus_message_iter_close_container(&v, &a);
		dbus_message_iter_close_container(out, &v);
	} else if (!strcmp(name, "Attributes") && i >= 0) {
		dbus_message_iter_open_container(out, DBUS_TYPE_VARIANT, "a{ss}", &v);
		dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "{ss}", &a);
		for (int j = 0; j < items[i].nattr; j++) {
			const char *k = items[i].key[j], *w = items[i].value[j];

			dbus_message_iter_open_container(&a, DBUS_TYPE_DICT_ENTRY, NULL, &e);
			dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &k);
			dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, &w);
			dbus_message_iter_close_container(&a, &e);
		}
		dbus_message_iter_close_container(&v, &a);
		dbus_message_iter_close_container(out, &v);
	} else
		return 0;
	return 1;
}

static DBusMessage *properties(DBusMessage *m, const char *path)
{
	static const char *const service[] = { "Collections", NULL };
	static const char *const coll[] = { "Items", "Label", "Locked", "Created", "Modified", NULL };
	static const char *const item[] = { "Locked", "Attributes", "Label", "Created", "Modified", NULL };
	const char *const *names = !strcmp(path, ROOT) ? service : item_at(path) >= 0 ? item : coll;
	DBusMessage *r = dbus_message_new_method_return(m);
	DBusMessageIter out, a, e;
	const char *iface = "", *name = "";

	dbus_message_iter_init_append(r, &out);
	if (dbus_message_is_method_call(m, PROPS, "Get")) {
		dbus_message_get_args(m, NULL, DBUS_TYPE_STRING, &iface, DBUS_TYPE_STRING, &name,
			DBUS_TYPE_INVALID);
		if (append_property(&out, path, name))
			return r;
		dbus_message_unref(r);
		return dbus_message_new_error(m, DBUS_ERROR_UNKNOWN_PROPERTY, name);
	}
	dbus_message_iter_open_container(&out, DBUS_TYPE_ARRAY, "{sv}", &a);
	for (; *names; names++) {
		dbus_message_iter_open_container(&a, DBUS_TYPE_DICT_ENTRY, NULL, &e);
		dbus_message_iter_append_basic(&e, DBUS_TYPE_STRING, names);
		append_property(&e, path, *names);
		dbus_message_iter_close_container(&a, &e);
	}
	dbus_message_iter_close_container(&out, &a);
	return r;
}

/* CreateItem(a{sv} properties, (oayays) secret, b replace). */
static DBusMessage *create_item(DBusMessage *m)
{
	struct item fresh = { .used = 1 };
	DBusMessageIter in, dict, entry, v, st, a;
	dbus_bool_t replace = FALSE;
	const char *name, *s, *none = "/";
	const unsigned char *bytes;
	char p[TEXT];
	const char *path = p;
	int slot = -1;
	DBusMessage *r;

	dbus_message_iter_init(m, &in);
	dbus_message_iter_recurse(&in, &dict);
	for (; dbus_message_iter_get_arg_type(&dict) == DBUS_TYPE_DICT_ENTRY; dbus_message_iter_next(&dict)) {
		dbus_message_iter_recurse(&dict, &entry);
		dbus_message_iter_get_basic(&entry, &name);
		dbus_message_iter_next(&entry);
		dbus_message_iter_recurse(&entry, &v);
		if (strstr(name, ".Label")) {
			dbus_message_iter_get_basic(&v, &s);
			copy(fresh.label, s);
		} else if (strstr(name, ".Attributes"))
			fresh.nattr = read_attrs(&v, fresh.key, fresh.value);
	}
	dbus_message_iter_next(&in);
	dbus_message_iter_recurse(&in, &st);
	dbus_message_iter_next(&st);
	dbus_message_iter_next(&st);
	dbus_message_iter_recurse(&st, &a);
	dbus_message_iter_get_fixed_array(&a, &bytes, &fresh.len);
	if (fresh.len > TEXT)
		return dbus_message_new_error(m, DBUS_ERROR_LIMITS_EXCEEDED, "secret too long");
	if (fresh.len > 0)
		memcpy(fresh.secret, bytes, (size_t)fresh.len);
	dbus_message_iter_next(&st);
	dbus_message_iter_get_basic(&st, &s);
	copy(fresh.type, s);
	dbus_message_iter_next(&in);
	dbus_message_iter_get_basic(&in, &replace);

	for (int i = 0; replace && i < ITEMS; i++)
		if (items[i].nattr == fresh.nattr && matches(&items[i], fresh.nattr, fresh.key, fresh.value))
			slot = i;
	say("  %s item '%s' (%d bytes)", slot >= 0 ? "REPLACES" : "new", fresh.label, fresh.len);
	for (int i = 0; slot < 0 && i < ITEMS; i++)
		if (!items[i].used)
			slot = i;
	if (slot < 0)
		return dbus_message_new_error(m, DBUS_ERROR_LIMITS_EXCEEDED, "store full");
	items[slot] = fresh;
	save();
	item_path(slot, p);
	r = dbus_message_new_method_return(m);
	dbus_message_append_args(r, DBUS_TYPE_OBJECT_PATH, &path, DBUS_TYPE_OBJECT_PATH, &none, DBUS_TYPE_INVALID);
	return r;
}

static DBusMessage *search(DBusMessage *m, int service)
{
	char key[ATTRS][TEXT], value[ATTRS][TEXT];
	DBusMessage *r = dbus_message_new_method_return(m);
	DBusMessageIter in, out;
	int pick[ITEMS] = { 0 }, n, found = 0;

	dbus_message_iter_init(m, &in);
	n = read_attrs(&in, key, value);
	for (int i = 0; i < ITEMS; i++)
		found += pick[i] = matches(&items[i], n, key, value) && !(is("locked-empty") && locked);
	for (int i = 0; i < n; i++)
		say("  %s=%s", key[i], value[i]);
	say("  found %d", found);
	dbus_message_iter_init_append(r, &out);
	if (service) {
		append_paths(&out, locked ? NULL : pick);
		append_paths(&out, locked ? pick : NULL);
	} else
		append_paths(&out, pick);
	return r;
}

/* The answer to Prompt, or NULL to leave the caller waiting. */
static void prompt(DBusConnection *bus)
{
	DBusMessage *sig;
	DBusMessageIter out, v, a;
	dbus_bool_t dismissed = !is("locked") && !is("locked-empty") && !is("late");

	if (is("hang")) {
		say("  prompt left unanswered");
		return;
	}
	if (is("die-prompt")) {
		say("  exiting");
		exit(0);
	}
	if (is("late"))
		sleep(12);
	if (!dismissed)
		locked = 0;
	say("  prompt %s", dismissed ? "CANCELLED" : "accepted, unlocked");
	sig = dbus_message_new_signal(PROMPT, "org.freedesktop.Secret.Prompt", "Completed");
	dbus_message_iter_init_append(sig, &out);
	dbus_message_iter_append_basic(&out, DBUS_TYPE_BOOLEAN, &dismissed);
	dbus_message_iter_open_container(&out, DBUS_TYPE_VARIANT, "ao", &v);
	dbus_message_iter_open_container(&v, DBUS_TYPE_ARRAY, "o", &a);
	for (int i = 0; !dismissed && i < nasked; i++) {
		const char *p = asked[i];

		dbus_message_iter_append_basic(&a, DBUS_TYPE_OBJECT_PATH, &p);
	}
	dbus_message_iter_close_container(&v, &a);
	dbus_message_iter_close_container(&out, &v);
	dbus_connection_send(bus, sig, NULL);
	dbus_message_unref(sig);
}

static DBusHandlerResult handle(DBusConnection *bus, DBusMessage *m, void *data)
{
	const char *path = dbus_message_get_path(m), *who = dbus_message_get_member(m);
	const char *none = "/", *s = "";
	DBusMessage *r = NULL;
	DBusMessageIter in, out, a, e, v;
	int i, ask = 0;

	(void)data;
	if (dbus_message_get_type(m) != DBUS_MESSAGE_TYPE_METHOD_CALL || strncmp(path, ROOT, strlen(ROOT)) != 0)
		return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
	say("%s %s", who, path + strlen(ROOT));
	i = item_at(path);
	if (dbus_message_has_interface(m, PROPS))
		r = properties(m, path);
	else if (dbus_message_is_method_call(m, SVC, "OpenSession")) {
		const char *session = SESSION, *empty = "";

		dbus_message_iter_init(m, &in);
		dbus_message_iter_get_basic(&in, &s);
		say("  algorithm %s", s);
		if (strcmp(s, "plain") != 0)
			r = dbus_message_new_error(m, DBUS_ERROR_NOT_SUPPORTED, "only plain");
		else {
			r = dbus_message_new_method_return(m);
			dbus_message_iter_init_append(r, &out);
			append_variant(&out, DBUS_TYPE_STRING, &empty);
			dbus_message_iter_append_basic(&out, DBUS_TYPE_OBJECT_PATH, &session);
		}
	} else if (!strcmp(who, "ReadAlias")) {
		delay();
		s = is("nocollection") ? none : COLL;
		r = dbus_message_new_method_return(m);
		dbus_message_append_args(r, DBUS_TYPE_OBJECT_PATH, &s, DBUS_TYPE_INVALID);
	} else if (!strcmp(who, "SearchItems")) {
		if (is("die-search")) {
			say("  exiting");
			exit(0);
		}
		r = search(m, !strcmp(path, ROOT));
	} else if (!strcmp(who, "Unlock")) {
		ask = locked;
		r = dbus_message_new_method_return(m);
		dbus_message_iter_init_append(r, &out);
		dbus_message_iter_init(m, &in);
		dbus_message_iter_recurse(&in, &e);
		dbus_message_iter_open_container(&out, DBUS_TYPE_ARRAY, "o", &a);
		for (nasked = 0; dbus_message_iter_get_arg_type(&e) == DBUS_TYPE_OBJECT_PATH && nasked < ITEMS;
		     dbus_message_iter_next(&e)) {
			dbus_message_iter_get_basic(&e, &s);
			say("  %s", s + strlen(ROOT));
			copy(asked[nasked++], s);
			if (!ask)
				dbus_message_iter_append_basic(&a, DBUS_TYPE_OBJECT_PATH, &s);
		}
		dbus_message_iter_close_container(&out, &a);
		s = ask ? PROMPT : none;
		dbus_message_iter_append_basic(&out, DBUS_TYPE_OBJECT_PATH, &s);
	} else if (!strcmp(who, "Prompt")) {
		r = dbus_message_new_method_return(m);
		dbus_connection_send(bus, r, NULL);
		dbus_message_unref(r);
		prompt(bus);
		return DBUS_HANDLER_RESULT_HANDLED;
	} else if (!strcmp(who, "GetSecret") || !strcmp(who, "GetSecrets")) {
		delay();
		if (is("die-read")) {
			say("  exiting");
			exit(0);
		}
		if (is("noreply")) {
			say("  left unanswered");
			return DBUS_HANDLER_RESULT_HANDLED;
		}
		if (locked || is("error"))
			r = dbus_message_new_error(m, locked ? "org.freedesktop.Secret.Error.IsLocked"
				: DBUS_ERROR_FAILED, "cannot read");
		else {
			r = dbus_message_new_method_return(m);
			dbus_message_iter_init_append(r, &out);
			if (i >= 0)
				append_secret(&out, &items[i]);
			else {
				dbus_message_iter_init(m, &in);
				dbus_message_iter_recurse(&in, &v);
				dbus_message_iter_open_container(&out, DBUS_TYPE_ARRAY, "{o(oayays)}", &a);
				for (; dbus_message_iter_get_arg_type(&v) == DBUS_TYPE_OBJECT_PATH;
				     dbus_message_iter_next(&v)) {
					dbus_message_iter_get_basic(&v, &s);
					if ((i = item_at(s)) < 0)
						continue;
					dbus_message_iter_open_container(&a, DBUS_TYPE_DICT_ENTRY, NULL, &e);
					dbus_message_iter_append_basic(&e, DBUS_TYPE_OBJECT_PATH, &s);
					append_secret(&e, &items[i]);
					dbus_message_iter_close_container(&a, &e);
				}
				dbus_message_iter_close_container(&out, &a);
			}
		}
	} else if (!strcmp(who, "CreateItem")) {
		r = locked ? dbus_message_new_error(m, "org.freedesktop.Secret.Error.IsLocked", "locked")
			: create_item(m);
	} else if (!strcmp(who, "CreateCollection")) {
		s = COLL;
		r = dbus_message_new_method_return(m);
		dbus_message_append_args(r, DBUS_TYPE_OBJECT_PATH, &s, DBUS_TYPE_OBJECT_PATH, &none, DBUS_TYPE_INVALID);
	} else if (!strcmp(who, "Delete") && i >= 0) {
		say("  DELETES item %d", i);
		items[i].used = 0;
		save();
		r = dbus_message_new_method_return(m);
		dbus_message_append_args(r, DBUS_TYPE_OBJECT_PATH, &none, DBUS_TYPE_INVALID);
	} else if (!strcmp(who, "Close") || !strcmp(who, "Dismiss"))
		r = dbus_message_new_method_return(m);
	else {
		say("  not supported");
		return DBUS_HANDLER_RESULT_NOT_YET_HANDLED;
	}
	dbus_connection_send(bus, r, NULL);
	dbus_message_unref(r);
	return DBUS_HANDLER_RESULT_HANDLED;
}

int main(int argc, char **argv)
{
	static const char *const modes[] = { "ok", "locked", "cancel", "hang", "locked-empty", "error",
		"noreply", "die-search", "die-read", "die-prompt", "nocollection", "late", "slow", "slower" };
	DBusConnection *bus;
	int known = 0;

	for (size_t i = 0; argc == 3 && i < sizeof modes / sizeof *modes; i++)
		known |= !strcmp(argv[1], modes[i]);
	if (!known) {
		fprintf(stderr, "usage: fake_secrets MODE STATE\n");
		return 2;
	}
	mode = argv[1];
	state = argv[2];
	locked = is("locked") || is("cancel") || is("hang") || is("locked-empty") ||
		is("late") || is("die-prompt");
	clock_gettime(CLOCK_MONOTONIC, &started);
	setvbuf(stderr, NULL, _IOLBF, 0);
	load();
	bus = dbus_bus_get(DBUS_BUS_SESSION, NULL);
	if (!bus || !dbus_connection_add_filter(bus, handle, NULL, NULL) ||
	    dbus_bus_request_name(bus, "org.freedesktop.secrets", DBUS_NAME_FLAG_DO_NOT_QUEUE, NULL) !=
	    DBUS_REQUEST_NAME_REPLY_PRIMARY_OWNER) {
		fprintf(stderr, "fake_secrets: cannot own org.freedesktop.secrets\n");
		return 1;
	}
	while (dbus_connection_read_write_dispatch(bus, -1))
		;
	return 0;
}
