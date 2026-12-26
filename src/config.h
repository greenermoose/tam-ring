/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: the tam-ring.ini configuration (arch/data-structures.md).
 */
#ifndef TAM_RING_CONFIG_H
#define TAM_RING_CONFIG_H

#include <stdbool.h>
#include <stddef.h>

#define RING_REFRESH_DEFAULT 90L          /* seconds, as pizauth */
#define RING_REFRESH_MAX     86400L       /* one day */
#define RING_CONFIG_MAX      (64 * 1024)  /* bytes */
#define RING_ACCOUNTS_MAX    256
#define RING_NAME_MAX        64

/* gpg is the default (decided 2026-11-28, plans/P02); secret-tool is
 * accepted for P05. age is refused. */
enum ring_backend {
	RING_BACKEND_GPG = 0,
	RING_BACKEND_SECRET_TOOL
};

/* How an account signs in: with OAuth2 tokens, or with an app password. */
enum ring_kind {
	RING_KIND_OAUTH2 = 0,
	RING_KIND_PASSWORD
};

/* A provider whose published settings tam-ring knows (plans/P04). */
enum ring_provider {
	RING_PROVIDER_NONE = 0,
	RING_PROVIDER_GOOGLE,
	RING_PROVIDER_YAHOO
};

/* One [account.<name>] section. Strings are NULL when not set. A
 * password account sets nothing but its kind and provider: the password
 * itself is in the store, never in the config. After a parse, the values
 * a provider supplies are filled in. */
struct ring_account {
	char *name;
	enum ring_provider provider;
	enum ring_kind kind;
	bool kind_set;            /* given in the section */
	bool scopes_preset;       /* scopes came from the provider */
	char *auth_uri;
	char *token_uri;
	char *client_id;
	char *client_id_cmd;
	char *client_secret;      /* secret: never printed, wiped on free */
	char *client_secret_cmd;
	char *scopes;             /* space-separated */
	char *redirect_uri;
	char *login_hint;
	long refresh_before_expiry;   /* seconds; -1: use [general] */
};

struct ring_config {
	enum ring_backend backend;
	bool backend_set;             /* given in [storage] */
	char *gpg_recipient;          /* key that state files are encrypted to */
	long refresh_before_expiry;   /* seconds */
	bool refresh_set;             /* given in [general] */
	char *http_listen;
	struct ring_account *accounts;
	size_t n_accounts;
};

/* An empty config with the defaults. */
void ring_config_init(struct ring_config *cfg);

/* Free everything in cfg, wiping secrets, and leave it empty. */
void ring_config_free(struct ring_config *cfg);

/* Parse and check INI text into cfg (initialized by the caller).
 * 0 on success; -1 with a message in err ("line 3: ...") otherwise.
 * cfg must be freed either way. */
int ring_config_parse(const char *text, struct ring_config *cfg,
                      char *err, size_t errlen);

/* Read the file at path and parse it. A missing file is not an error
 * unless must_exist: cfg stays empty and *found is false. A file that
 * holds a client_secret must not be open to group or others.
 * 0 on success; -1 with a message in err ("<path>: ..."). The file's
 * bytes are wiped from memory after parsing. */
int ring_config_load(const char *path, bool must_exist,
                     struct ring_config *cfg, bool *found,
                     char *err, size_t errlen);

/* Parse "90", "90s", "5m" or "1h" into seconds (0 to RING_REFRESH_MAX).
 * 0 on success, -1 otherwise. */
int ring_parse_duration(const char *s, long *out);

const char *ring_backend_name(enum ring_backend b);
const char *ring_kind_name(enum ring_kind k);

/* "google" or "yahoo"; NULL for RING_PROVIDER_NONE. */
const char *ring_provider_name(enum ring_provider p);

/* The lead time that applies to an account. */
long ring_account_refresh(const struct ring_config *cfg,
                          const struct ring_account *a);

#endif
