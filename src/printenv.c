/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring printenv: show resolved paths and settings, secrets hidden.
 */
#include "printenv.h"
#include "store.h"

static void kv(FILE *out, const char *key, const char *value)
{
	if (value)
		fprintf(out, "%s = %s\n", key, value);
}

#define FROM_PROVIDER " (from provider)"

static void kv_from(FILE *out, const char *key, const char *value,
                    bool preset)
{
	if (value)
		fprintf(out, "%s = %s%s\n", key, value,
		        preset ? FROM_PROVIDER : "");
}

void ring_printenv(FILE *out, const struct ring_env *env,
                   const struct ring_config *cfg)
{
	fprintf(out, "version = %s\n", env->version);
	fprintf(out, "config = %s\n",
	        env->config_path ? env->config_path : "(unknown)");
	fprintf(out, "config_found = %s\n", env->config_found ? "yes" : "no");
	fprintf(out, "state_dir = %s\n",
	        env->state_dir ? env->state_dir : "(unknown)");

	fprintf(out, "\n[storage]\nbackend = %s%s\n",
	        ring_backend_name(cfg->backend),
	        cfg->backend_set ? "" : " (default)");
	fprintf(out, "gpg_recipient = %s\n",
	        cfg->gpg_recipient ? cfg->gpg_recipient : "(not set)");

	fprintf(out, "\n[general]\nrefresh_before_expiry = %lds%s\n",
	        cfg->refresh_before_expiry,
	        cfg->refresh_set ? "" : " (default)");
	fprintf(out, "http_listen = %s\n",
	        cfg->http_listen ? cfg->http_listen : "(not set)");

	for (size_t i = 0; i < cfg->n_accounts; i++) {
		const struct ring_account *a = &cfg->accounts[i];
		fprintf(out, "\n[account.%s]\n", a->name);
		bool preset = a->provider != RING_PROVIDER_NONE;
		kv(out, "provider", ring_provider_name(a->provider));
		fprintf(out, "kind = %s%s\n", ring_kind_name(a->kind),
		        a->kind_set ? "" : preset ? FROM_PROVIDER : " (default)");
		kv_from(out, "auth_uri", a->auth_uri, preset);
		kv_from(out, "token_uri", a->token_uri, preset);
		kv(out, "client_id", a->client_id);
		kv(out, "client_id_cmd", a->client_id_cmd);
		if (a->client_secret)
			kv(out, "client_secret", "(set, hidden)");
		kv(out, "client_secret_cmd", a->client_secret_cmd);
		kv_from(out, "scopes", a->scopes, a->scopes_preset);
		kv(out, "redirect_uri", a->redirect_uri);
		kv(out, "login_hint", a->login_hint);
		if (a->kind == RING_KIND_OAUTH2)
			fprintf(out, "refresh_before_expiry = %lds%s\n",
			        ring_account_refresh(cfg, a),
			        a->refresh_before_expiry >= 0
			            ? "" : " (from [general])");
		fprintf(out, "state = %s\n",
		        env->state_dir && ring_store_has(env->state_dir, a->name)
		            ? "stored" : "none yet");
	}
}
