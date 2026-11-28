# Data structures

As built in 0.1.0. `src/config.h` is the source of truth.

## The modules

    src/main.c       argument parsing, the startup guard, printenv
    src/config.c     reading and checking tam-ring.ini
    src/printenv.c   printing a config with secrets hidden
    src/secret.c     ring_wipe and ring_secret_free

## struct ring_config

One parsed `tam-ring.ini`.

    backend                 enum: unset, gpg, age, secret-tool
    refresh_before_expiry   seconds, default 90
    refresh_set             whether [general] gave it
    http_listen             "host:port" or NULL
    accounts, n_accounts    the [account.<name>] sections, in file order

`ring_config_init` gives the defaults; `ring_config_free` frees
everything, wiping `client_secret`, and leaves an empty config.

## struct ring_account

One `[account.<name>]` section. Every string is NULL when not set.

    name                    letters, digits, @ . _ + -; up to 64; not
                            starting with "." (it will name state files)
    auth_uri, token_uri     https:// with a host and no #fragment
    client_id               or client_id_cmd: exactly one
    client_secret           or client_secret_cmd: at most one; secret
    scopes                  space-separated
    redirect_uri            http://localhost or http://127.0.0.1, with
                            an optional port and path
    login_hint              no spaces
    refresh_before_expiry   seconds, or -1 to use [general]

`ring_account_refresh` gives the lead time that applies.

## Reading a config

`ring_config_load` opens the file once, checks it is a regular file of at
most 64 KiB, reads it into one buffer of exactly that size, parses it with
`tam_ini_parse_string` and wipes the buffer. The permission check on a
file holding a `client_secret` uses the same open file, so a file swapped
between the check and the read cannot slip through. libtam's parser keeps
an unwiped copy of the text (B1).

The parse callback checks each value as it arrives, so an error names its
line. Checks that need the whole account (both endpoints present, one
`client_id` form, not both secret forms) run after the parse and name the
account.

## Paths

    config   tam_xdg_path(TAM_XDG_CONFIG, "tam-ring", "tam-ring.ini")
             $XDG_CONFIG_HOME/tamlinux/tam-ring/tam-ring.ini
    state    tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL)
             $XDG_STATE_HOME/tamlinux/tam-ring/

Neither directory is created in 0.1.0.

## Exit status

    0   done
    1   a config or runtime error, explained on stderr
    2   a usage error
