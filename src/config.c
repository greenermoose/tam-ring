/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: reading and checking tam-ring.ini.
 *
 * The parse is strict: an unknown section or key, a key given twice, an
 * empty value or a control character is an error, so nothing in the file
 * is silently ignored. Error messages name keys and sections, never
 * values, because a value may be a secret.
 */
#include "config.h"
#include "secret.h"

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <tam.h>
#include <unistd.h>

enum value_kind {
	V_TEXT,         /* any printable text */
	V_HTTPS,        /* an https:// endpoint */
	V_REDIRECT,     /* http://localhost or http://127.0.0.1 */
	V_TOKEN         /* text without spaces */
};

struct account_field {
	const char *key;
	size_t offset;
	enum value_kind kind;
};

#define FIELD(k, kind) { #k, offsetof(struct ring_account, k), kind }

static const struct account_field account_fields[] = {
	FIELD(auth_uri, V_HTTPS),
	FIELD(token_uri, V_HTTPS),
	FIELD(client_id, V_TOKEN),
	FIELD(client_id_cmd, V_TEXT),
	FIELD(client_secret, V_TOKEN),
	FIELD(client_secret_cmd, V_TEXT),
	FIELD(scopes, V_TEXT),
	FIELD(redirect_uri, V_REDIRECT),
	FIELD(login_hint, V_TOKEN),
};

#define N_FIELDS (sizeof account_fields / sizeof account_fields[0])

/* What each provider publishes, checked 2026-12-26.
 *
 * google: https://developers.google.com/identity/protocols/oauth2/native-app
 *   (endpoints; desktop apps always get a refresh token, so no
 *   access_type is sent) and
 *   https://developers.google.com/workspace/gmail/imap/xoauth2-protocol
 *   (the scope for IMAP and SMTP).
 * yahoo: https://senders.yahooinc.com/developer/documentation/ offers the
 *   mail scopes only to approved apps, so it has no OAuth2 values here;
 *   https://help.yahoo.com/kb/SLN15241.html gives app passwords. */
struct preset {
	enum ring_provider provider;
	const char *name;
	enum ring_kind kind;      /* when the section gives none */
	const char *auth_uri;     /* NULL: no OAuth2 for mail programs */
	const char *token_uri;
	const char *scopes;
};

static const struct preset presets[] = {
	{ RING_PROVIDER_GOOGLE, "google", RING_KIND_OAUTH2,
	  "https://accounts.google.com/o/oauth2/v2/auth",
	  "https://oauth2.googleapis.com/token",
	  "https://mail.google.com/" },
	{ RING_PROVIDER_YAHOO, "yahoo", RING_KIND_PASSWORD, NULL, NULL, NULL },
};

#define N_PRESETS (sizeof presets / sizeof presets[0])

struct parse_ctx {
	struct ring_config *cfg;
	char *err;
	size_t errlen;
	bool failed;
};

static void set_err(char *err, size_t errlen, const char *fmt, ...)
	TAM_PRINTF(3, 4);

static void set_err(char *err, size_t errlen, const char *fmt, ...)
{
	if (!err || errlen == 0)
		return;
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(err, errlen, fmt, ap);
	va_end(ap);
}

static char **field_slot(struct ring_account *a, const struct account_field *f)
{
	return (char **)(void *)((char *)a + f->offset);
}

const char *ring_backend_name(enum ring_backend b)
{
	switch (b) {
	case RING_BACKEND_GPG:
		return "gpg";
	case RING_BACKEND_SECRET_TOOL:
		return "secret-tool";
	}
	return NULL;
}

const char *ring_kind_name(enum ring_kind k)
{
	switch (k) {
	case RING_KIND_OAUTH2:
		return "oauth2";
	case RING_KIND_PASSWORD:
		return "password";
	}
	return NULL;
}

static const struct preset *find_preset(enum ring_provider p)
{
	for (size_t i = 0; i < N_PRESETS; i++)
		if (presets[i].provider == p)
			return &presets[i];
	return NULL;
}

const char *ring_provider_name(enum ring_provider p)
{
	const struct preset *preset = find_preset(p);
	return preset ? preset->name : NULL;
}

void ring_config_init(struct ring_config *cfg)
{
	memset(cfg, 0, sizeof *cfg);
	cfg->refresh_before_expiry = RING_REFRESH_DEFAULT;
}

static void account_free(struct ring_account *a)
{
	free(a->name);
	for (size_t i = 0; i < N_FIELDS; i++) {
		char **slot = field_slot(a, &account_fields[i]);
		if (strcmp(account_fields[i].key, "client_secret") == 0)
			ring_secret_free(*slot);
		else
			free(*slot);
		*slot = NULL;
	}
}

void ring_config_free(struct ring_config *cfg)
{
	for (size_t i = 0; i < cfg->n_accounts; i++)
		account_free(&cfg->accounts[i]);
	free(cfg->accounts);
	free(cfg->http_listen);
	free(cfg->gpg_recipient);
	ring_config_init(cfg);
}

long ring_account_refresh(const struct ring_config *cfg,
                          const struct ring_account *a)
{
	return a->refresh_before_expiry >= 0 ? a->refresh_before_expiry
	                                     : cfg->refresh_before_expiry;
}

int ring_parse_duration(const char *s, long *out)
{
	if (!s || !isdigit((unsigned char)*s))
		return -1;
	long v = 0;
	const char *p = s;
	while (isdigit((unsigned char)*p)) {
		if (v > (LONG_MAX - 9) / 10)
			return -1;
		v = v * 10 + (*p - '0');
		p++;
	}
	long mul = 1;
	if (*p == 's')
		p++;
	else if (*p == 'm')
		mul = 60, p++;
	else if (*p == 'h')
		mul = 3600, p++;
	if (*p != '\0' || v > RING_REFRESH_MAX / mul)
		return -1;
	*out = v * mul;
	return 0;
}

/* A port number, 1 to 65535, at *p; advances p past it. */
static bool take_port(const char **p)
{
	const char *s = *p;
	long v = 0;
	if (!isdigit((unsigned char)*s))
		return false;
	while (isdigit((unsigned char)*s)) {
		v = v * 10 + (*s - '0');
		if (v > 65535)
			return false;
		s++;
	}
	if (v == 0)
		return false;
	*p = s;
	return true;
}

/* NULL when the value is acceptable, else why not. */
static const char *check_value(const char *v, enum value_kind kind)
{
	if (*v == '\0')
		return "has no value";
	for (const unsigned char *c = (const unsigned char *)v; *c; c++)
		if (*c < 0x20 || *c == 0x7f)
			return "contains a control character";

	switch (kind) {
	case V_TEXT:
		return NULL;
	case V_TOKEN:
		return strchr(v, ' ') ? "may not contain spaces" : NULL;
	case V_HTTPS: {
		if (strncmp(v, "https://", 8) != 0)
			return "must start with https://";
		const char *host = v + 8;
		if (*host == '\0' || *host == '/' || *host == '?' || *host == ':')
			return "has no host";
		break;
	}
	case V_REDIRECT: {
		const char *rest;
		if (strncmp(v, "http://localhost", 16) == 0 ||
		    strncmp(v, "http://127.0.0.1", 16) == 0)
			rest = v + 16;
		else
			return "must start with http://localhost or "
			       "http://127.0.0.1";
		if (*rest == ':') {
			rest++;
			if (!take_port(&rest))
				return "has a bad port";
		}
		if (*rest != '\0' && *rest != '/')
			return "must be localhost or 127.0.0.1, a port and a path";
		break;
	}
	}
	if (strchr(v, ' '))
		return "may not contain spaces";
	if (strchr(v, '#'))
		return "may not have a #fragment";
	return NULL;
}

/* host:port, with an IPv6 host in brackets. */
static const char *check_listen(const char *v)
{
	const char *why = check_value(v, V_TOKEN);
	if (why)
		return why;
	const char *colon = strrchr(v, ':');
	if (!colon || colon == v)
		return "must be host:port";
	bool bracketed = v[0] == '[' && colon[-1] == ']';
	if (!bracketed && (v[0] == '[' || memchr(v, ':', (size_t)(colon - v))))
		return "must be [address]:port for IPv6";
	const char *p = colon + 1;
	if (!take_port(&p) || *p != '\0')
		return "has a bad port";
	return NULL;
}

static bool account_name_ok(const char *name)
{
	size_t n = strlen(name);
	if (n == 0 || n > RING_NAME_MAX || name[0] == '.')
		return false;
	for (size_t i = 0; i < n; i++) {
		unsigned char c = (unsigned char)name[i];
		if (!isalnum(c) && !strchr("@._+-", c))
			return false;
	}
	return true;
}

static struct ring_account *find_or_add_account(struct parse_ctx *ctx,
                                                const char *name)
{
	struct ring_config *cfg = ctx->cfg;
	for (size_t i = 0; i < cfg->n_accounts; i++)
		if (strcmp(cfg->accounts[i].name, name) == 0)
			return &cfg->accounts[i];
	if (cfg->n_accounts >= RING_ACCOUNTS_MAX) {
		set_err(ctx->err, ctx->errlen, "more than %d accounts",
		        RING_ACCOUNTS_MAX);
		return NULL;
	}
	struct ring_account *grown = realloc(cfg->accounts,
		(cfg->n_accounts + 1) * sizeof *grown);
	if (!grown) {
		set_err(ctx->err, ctx->errlen, "out of memory");
		return NULL;
	}
	cfg->accounts = grown;
	struct ring_account *a = &grown[cfg->n_accounts];
	memset(a, 0, sizeof *a);
	a->refresh_before_expiry = -1;
	a->name = strdup(name);
	if (!a->name) {
		set_err(ctx->err, ctx->errlen, "out of memory");
		return NULL;
	}
	cfg->n_accounts++;
	return a;
}

#define FAIL(...) do { \
	set_err(ctx->err, ctx->errlen, __VA_ARGS__); \
	ctx->failed = true; \
	return 1; \
} while (0)

static int set_string(struct parse_ctx *ctx, char **slot, const char *section,
                      const char *name, const char *value)
{
	if (*slot)
		FAIL("'%s' is given twice in [%s]", name, section);
	*slot = strdup(value);
	if (!*slot)
		FAIL("out of memory");
	return 0;
}

static int handle_account(struct parse_ctx *ctx, const char *section,
                          const char *account, const char *name,
                          const char *value)
{
	if (!account_name_ok(account))
		FAIL("account name in [%s] may only use letters, digits and "
		     "@ . _ + - (up to %d, not starting with .)",
		     section, RING_NAME_MAX);
	struct ring_account *a = find_or_add_account(ctx, account);
	if (!a) {
		ctx->failed = true;
		return 1;
	}
	if (strcmp(name, "kind") == 0) {
		if (a->kind_set)
			FAIL("'kind' is given twice in [%s]", section);
		a->kind_set = true;
		if (strcmp(value, "oauth2") == 0)
			a->kind = RING_KIND_OAUTH2;
		else if (strcmp(value, "password") == 0)
			a->kind = RING_KIND_PASSWORD;
		else
			FAIL("'kind' in [%s] must be oauth2 or password", section);
		return 0;
	}
	if (strcmp(name, "provider") == 0) {
		if (a->provider != RING_PROVIDER_NONE)
			FAIL("'provider' is given twice in [%s]", section);
		for (size_t i = 0; i < N_PRESETS; i++)
			if (strcmp(value, presets[i].name) == 0)
				a->provider = presets[i].provider;
		if (a->provider == RING_PROVIDER_NONE)
			FAIL("'provider' in [%s] must be google or yahoo; for "
			     "any other, leave it out", section);
		return 0;
	}
	if (strcmp(name, "password") == 0)
		FAIL("a password does not go in this file; take it out of [%s] "
		     "and run tam-ring password %s", section, account);
	if (strcmp(name, "refresh_before_expiry") == 0) {
		if (a->refresh_before_expiry >= 0)
			FAIL("'%s' is given twice in [%s]", name, section);
		if (ring_parse_duration(value, &a->refresh_before_expiry) < 0)
			FAIL("'%s' in [%s] must be seconds, or a number with "
			     "s, m or h, up to one day", name, section);
		return 0;
	}
	for (size_t i = 0; i < N_FIELDS; i++) {
		const struct account_field *f = &account_fields[i];
		if (strcmp(name, f->key) != 0)
			continue;
		const char *why = check_value(value, f->kind);
		if (why)
			FAIL("'%s' in [%s] %s", name, section, why);
		return set_string(ctx, field_slot(a, f), section, name, value);
	}
	FAIL("unknown key '%s' in [%s]", name, section);
}

static int handler(void *user, const char *section, const char *name,
                   const char *value)
{
	struct parse_ctx *ctx = user;
	struct ring_config *cfg = ctx->cfg;

	if (section[0] == '\0')
		FAIL("'%s' is outside any [section]", name);

	if (strcmp(section, "storage") == 0) {
		if (strcmp(name, "gpg_recipient") == 0) {
			const char *why = check_value(value, V_TEXT);
			if (why)
				FAIL("'gpg_recipient' in [storage] %s", why);
			return set_string(ctx, &cfg->gpg_recipient, section, name,
			                  value);
		}
		if (strcmp(name, "backend") != 0)
			FAIL("unknown key '%s' in [storage]", name);
		if (cfg->backend_set)
			FAIL("'backend' is given twice in [storage]");
		cfg->backend_set = true;
		if (strcmp(value, "gpg") == 0)
			cfg->backend = RING_BACKEND_GPG;
		else if (strcmp(value, "secret-tool") == 0)
			cfg->backend = RING_BACKEND_SECRET_TOOL;
		else if (strcmp(value, "age") == 0)
			FAIL("'backend' age is not supported: it cannot decrypt "
			     "unattended without an unprotected key; use gpg");
		else
			FAIL("'backend' in [storage] must be gpg or secret-tool");
		return 0;
	}

	if (strcmp(section, "general") == 0) {
		if (strcmp(name, "refresh_before_expiry") == 0) {
			if (cfg->refresh_set)
				FAIL("'%s' is given twice in [general]", name);
			cfg->refresh_set = true;
			if (ring_parse_duration(value,
			                        &cfg->refresh_before_expiry) < 0)
				FAIL("'%s' in [general] must be seconds, or a "
				     "number with s, m or h, up to one day", name);
			return 0;
		}
		if (strcmp(name, "http_listen") == 0) {
			const char *why = check_listen(value);
			if (why)
				FAIL("'http_listen' in [general] %s", why);
			return set_string(ctx, &cfg->http_listen, section, name,
			                  value);
		}
		FAIL("unknown key '%s' in [general]", name);
	}

	if (strncmp(section, "account.", 8) == 0)
		return handle_account(ctx, section, section + 8, name, value);

	FAIL("unknown section [%s]", section);
}

/* Fill in what the account's provider supplies. This runs after the
 * parse, so the order of the lines does not matter. The endpoints cannot
 * be replaced: a client_secret or token must only go to the provider the
 * account names. */
static int apply_provider(struct ring_account *a, char *err, size_t errlen)
{
	const struct preset *p = find_preset(a->provider);
	if (!p)
		return 0;
	if (!a->kind_set)
		a->kind = p->kind;
	if (a->kind == RING_KIND_PASSWORD)
		return 0;
	if (!p->auth_uri) {
		set_err(err, errlen, "[account.%s]: %s lets only apps it has "
		        "approved use oauth2 for mail; take out 'kind' and use "
		        "an app password", a->name, p->name);
		return -1;
	}
	if (a->auth_uri || a->token_uri) {
		set_err(err, errlen, "[account.%s]: provider %s already sets "
		        "'%s'; take one of them out", a->name, p->name,
		        a->auth_uri ? "auth_uri" : "token_uri");
		return -1;
	}
	a->auth_uri = strdup(p->auth_uri);
	a->token_uri = strdup(p->token_uri);
	if (!a->scopes) {
		a->scopes = strdup(p->scopes);
		a->scopes_preset = true;
	}
	if (!a->auth_uri || !a->token_uri || !a->scopes) {
		set_err(err, errlen, "out of memory");
		return -1;
	}
	return 0;
}

/* The checks that need the whole account. */
static int check_account(struct ring_account *a, char *err, size_t errlen)
{
	if (apply_provider(a, err, errlen) < 0)
		return -1;
	if (a->kind == RING_KIND_PASSWORD) {
		const char *extra = a->refresh_before_expiry >= 0
		                        ? "refresh_before_expiry" : NULL;
		for (size_t i = 0; i < N_FIELDS && !extra; i++)
			if (*field_slot(a, &account_fields[i]))
				extra = account_fields[i].key;
		if (!extra)
			return 0;
		set_err(err, errlen, "[account.%s] is a password account, so it "
		        "cannot have '%s'", a->name, extra);
		return -1;
	}
	if (!a->auth_uri || !a->token_uri) {
		set_err(err, errlen, "[account.%s] needs auth_uri and token_uri",
		        a->name);
		return -1;
	}
	if (!a->client_id == !a->client_id_cmd) {
		set_err(err, errlen, "[account.%s] needs exactly one of "
		        "client_id and client_id_cmd", a->name);
		return -1;
	}
	if (a->client_secret && a->client_secret_cmd) {
		set_err(err, errlen, "[account.%s] sets both client_secret and "
		        "client_secret_cmd; keep one", a->name);
		return -1;
	}
	return 0;
}

int ring_config_parse(const char *text, struct ring_config *cfg,
                      char *err, size_t errlen)
{
	char msg[256] = "";
	struct parse_ctx ctx = { cfg, msg, sizeof msg, false };

	int line = tam_ini_parse_string(text, handler, &ctx);
	if (line < 0) {
		set_err(err, errlen, "cannot read the text");
		return -1;
	}
	if (line > 0) {
		if (ctx.failed)
			set_err(err, errlen, "line %d: %s", line, msg);
		else
			set_err(err, errlen, "line %d: not a [section] or a "
			        "name = value line", line);
		return -1;
	}
	for (size_t i = 0; i < cfg->n_accounts; i++)
		if (check_account(&cfg->accounts[i], err, errlen) < 0)
			return -1;
	return 0;
}

static bool has_client_secret(const struct ring_config *cfg)
{
	for (size_t i = 0; i < cfg->n_accounts; i++)
		if (cfg->accounts[i].client_secret)
			return true;
	return false;
}

int ring_config_load(const char *path, bool must_exist,
                     struct ring_config *cfg, bool *found,
                     char *err, size_t errlen)
{
	*found = false;
	/* Non-blocking open, so a FIFO cannot stall us before fstat. */
	int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOCTTY | O_NONBLOCK);
	if (fd < 0) {
		if (errno == ENOENT && !must_exist)
			return 0;
		set_err(err, errlen, "%s: %s", path, strerror(errno));
		return -1;
	}
	struct stat st;
	if (fstat(fd, &st) < 0 || !S_ISREG(st.st_mode)) {
		set_err(err, errlen, "%s: not a regular file", path);
		close(fd);
		return -1;
	}
	if (st.st_size > RING_CONFIG_MAX) {
		set_err(err, errlen, "%s: larger than %d bytes", path,
		        RING_CONFIG_MAX);
		close(fd);
		return -1;
	}

	/* One buffer of the file's size, read once and wiped after, so no
	 * copy of a secret is left in freed memory by a growing buffer. */
	size_t size = (size_t)st.st_size;
	char *buf = malloc(size + 1);
	if (!buf) {
		set_err(err, errlen, "%s: out of memory", path);
		close(fd);
		return -1;
	}
	size_t len = 0;
	while (len < size) {
		ssize_t n = read(fd, buf + len, size - len);
		if (n < 0 && errno == EINTR)
			continue;
		if (n < 0) {
			set_err(err, errlen, "%s: %s", path, strerror(errno));
			ring_wipe(buf, size + 1);
			free(buf);
			close(fd);
			return -1;
		}
		if (n == 0)
			break;
		len += (size_t)n;
	}
	close(fd);
	buf[len] = '\0';

	int rc = 0;
	char msg[300];
	if (memchr(buf, '\0', len)) {
		set_err(err, errlen, "%s: contains a NUL byte", path);
		rc = -1;
	} else if (ring_config_parse(buf, cfg, msg, sizeof msg) < 0) {
		set_err(err, errlen, "%s: %s", path, msg);
		rc = -1;
	}
	ring_wipe(buf, size + 1);
	free(buf);
	if (rc < 0)
		return -1;

	if (has_client_secret(cfg) && (st.st_mode & (S_IRWXG | S_IRWXO))) {
		set_err(err, errlen, "%s: holds a client_secret but group or "
		        "others have access; run chmod 600 on it, or use "
		        "client_secret_cmd", path);
		return -1;
	}
	*found = true;
	return 0;
}
