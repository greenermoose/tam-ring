/* SPDX-License-Identifier: GPL-3.0-or-later */
/*
 * tam-ring: an on-demand OAuth2 credential manager for Tamlinux.
 *
 * Exit status: 0 done, 1 transient/config/runtime, 2 usage,
 * 3 needs a new login.
 */
#include "authorize.h"
#include "access.h"
#include "config.h"
#include "printenv.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <tam.h>
/* Built and tested against libtam 0.20.7 (libtam work/W36). */
#if TAM_VERSION_MAJOR == 0 && (TAM_VERSION_MINOR < 20 || \
    (TAM_VERSION_MINOR == 20 && TAM_VERSION_PATCH < 7))
#error "tam-ring needs libtam 0.20.7 or later"
#endif

#ifndef TAM_RING_VERSION
#define TAM_RING_VERSION "unknown"
#endif

static void usage(FILE *fp)
{
	fprintf(fp,
		"usage: tam-ring [-c FILE] <command>\n"
		"\n"
		"Commands:\n"
		"  access <account>      print an access token, refreshing if near expiry\n"
		"  authorize <account> [--nohint]\n"
		"                    print a sign-in URL and wait for the "
		"callback\n"
		"  printenv          print paths and settings, secrets hidden\n"
		"  renew <account>       refresh an account now\n"
		"\n"
		"Options:\n"
		"  -c, --config FILE use FILE instead of\n"
		"                    $XDG_CONFIG_HOME/tamlinux/tam-ring/"
		"tam-ring.ini\n"
		"  --version         print the version\n"
		"  -h, --help        print this help\n"
		"\n"
		"show and the code exchange come in later versions;\n"
		"see ROADMAP.md.\n");
}

static int cmd_printenv(const char *config_path)
{
	bool explicit_path = config_path != NULL;
	char *default_path = NULL;
	if (!explicit_path) {
		default_path = tam_xdg_path(TAM_XDG_CONFIG, "tam-ring",
		                            "tam-ring.ini", false);
		config_path = default_path;
	}
	char *state_dir = tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL, false);

	struct ring_config cfg;
	ring_config_init(&cfg);
	bool found = false;
	char err[512];
	int rc = 0;
	if (config_path &&
	    ring_config_load(config_path, explicit_path, &cfg, &found, err,
	                     sizeof err) < 0) {
		fprintf(stderr, "tam-ring: %s\n", err);
		rc = 1;
	} else {
		struct ring_env env = {
			TAM_RING_VERSION, config_path, found, state_dir
		};
		ring_printenv(stdout, &env, &cfg);
		if (fflush(stdout) != 0)
			rc = 1;
	}
	ring_config_free(&cfg);
	free(default_path);
	free(state_dir);
	return rc;
}

static int cmd_authorize(const char *config_path, const char *account,
                         bool no_hint)
{
	char *default_path = NULL;
	if (!config_path) {
		default_path = tam_xdg_path(TAM_XDG_CONFIG, "tam-ring",
		                            "tam-ring.ini", false);
		config_path = default_path;
	}
	struct ring_config cfg;
	ring_config_init(&cfg);
	bool found = false;
	char err[512];
	int rc = 0;
	if (!config_path) {
		fprintf(stderr, "tam-ring: cannot find the config path\n");
		rc = 1;
	} else if (ring_config_load(config_path, true, &cfg, &found, err,
	                            sizeof err) < 0) {
		fprintf(stderr, "tam-ring: %s\n", err);
		rc = 1;
	} else {
		const struct ring_account *a = ring_find_account(&cfg, account);
		if (!a) {
			fprintf(stderr, "tam-ring: no account '%s'\n", account);
			rc = 1;
		} else {
			rc = ring_authorize(&cfg, a, no_hint, stdout, stderr);
		}
	}
	ring_config_free(&cfg);
	free(default_path);
	return rc;
}

static int cmd_access(const char *config_path, const char *account,
                      bool renew)
{
	char *default_path = NULL;
	if (!config_path) {
		default_path = tam_xdg_path(TAM_XDG_CONFIG, "tam-ring",
		                            "tam-ring.ini", false);
		config_path = default_path;
	}
	struct ring_config cfg;
	ring_config_init(&cfg);
	bool found = false;
	char err[512];
	int rc = RING_EXIT_TRANSIENT;
	if (!config_path) {
		fprintf(stderr, "tam-ring: cannot find the config path\n");
		rc = RING_EXIT_TRANSIENT;
	} else if (ring_config_load(config_path, true, &cfg, &found, err,
	                            sizeof err) < 0) {
		fprintf(stderr, "tam-ring: %s\n", err);
		rc = RING_EXIT_TRANSIENT;
	} else {
		const struct ring_account *a = ring_find_account(&cfg, account);
		if (!a) {
			fprintf(stderr, "tam-ring: no account '%s'\n", account);
			rc = RING_EXIT_TRANSIENT;
		} else {
			rc = ring_access(&cfg, a, renew, stdout, stderr);
		}
	}
	ring_config_free(&cfg);
	free(default_path);
	return rc;
}

int main(int argc, char **argv)
{
	if (tam_install_guard("tam-ring") != 0)
		return 1;

	const char *config_path = NULL;
	const char *command = NULL;
	int i;
	for (i = 1; i < argc; i++) {
		const char *a = argv[i];
		if (strcmp(a, "--version") == 0) {
			printf("tam-ring %s\n", TAM_RING_VERSION);
			return 0;
		}
		if (strcmp(a, "-h") == 0 || strcmp(a, "--help") == 0) {
			usage(stdout);
			return 0;
		}
		if (strcmp(a, "-c") == 0 || strcmp(a, "--config") == 0) {
			if (i + 1 >= argc || argv[i + 1][0] == '\0') {
				fprintf(stderr, "tam-ring: %s needs a file\n", a);
				return 2;
			}
			config_path = argv[++i];
			continue;
		}
		if (strncmp(a, "--config=", 9) == 0 && a[9] != '\0') {
			config_path = a + 9;
			continue;
		}
		if (a[0] == '-') {
			fprintf(stderr, "tam-ring: unknown option '%s'\n", a);
			usage(stderr);
			return 2;
		}
		command = a;
		i++;
		break;
	}

	if (!command) {
		usage(stderr);
		return 2;
	}
	if (strcmp(command, "authorize") == 0) {
		const char *account = NULL;
		bool no_hint = false;
		for (; i < argc; i++) {
			const char *a = argv[i];
			if (strcmp(a, "--nohint") == 0) {
				no_hint = true;
				continue;
			}
			if (a[0] == '-') {
				fprintf(stderr, "tam-ring: unknown option '%s'\n",
				        a);
				usage(stderr);
				return 2;
			}
			if (account) {
				fprintf(stderr, "tam-ring: authorize takes one "
				        "account\n");
				return 2;
			}
			account = a;
		}
		if (!account) {
			fprintf(stderr, "tam-ring: authorize needs an "
			        "account\n");
			usage(stderr);
			return 2;
		}
		return cmd_authorize(config_path, account, no_hint);
	}
	if (strcmp(command, "access") == 0 ||
	    strcmp(command, "renew") == 0) {
		if (i < argc) {
			const char *account = argv[i++];
			if (i < argc) {
				fprintf(stderr, "tam-ring: %s takes one account\n",
				        command);
				return 2;
			}
			if (!account || !*account)
				return 2;
			return cmd_access(config_path, account,
			                  strcmp(command, "renew") == 0);
		}
		fprintf(stderr, "tam-ring: %s needs an account\n", command);
		usage(stderr);
		return 2;
	}
	if (strcmp(command, "printenv") == 0) {
		if (i < argc) {
			fprintf(stderr, "tam-ring: printenv takes no arguments\n");
			return 2;
		}
		return cmd_printenv(config_path);
	}
	fprintf(stderr, "tam-ring: unknown command '%s'\n", command);
	usage(stderr);
	return 2;
}
