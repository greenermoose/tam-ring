# Data structures

As built in 0.4.7. The headers in `src/` are the source of truth.

## The modules

    src/main.c       argument parsing, the startup guard, printenv
    src/authorize.c  the authorization URL and the authorize command
    src/access.c     access and renew: printing a credential
    src/password.c   asking for an app password and storing it
    src/config.c     reading and checking tam-ring.ini
    src/printenv.c   printing a config with secrets hidden
    src/secret.c     ring_wipe and ring_secret_free
    src/json.c       the token-response reader
    src/record.c     the stored record and the refresh merge rule
    src/crypt.c      encryption backends (gpg)
    src/store.c      the lock file and the encrypted state file
    src/http.c       HTTPS form posts through curl
    src/pkce.c       PKCE verifier and challenge, and the state
    src/listen.c     the one-shot callback listener

`authorize`, `access` and `renew` use the store, curl and the reader.
`password`, and `access` on a password account, use only the store.

## struct ring_config

One parsed `tam-ring.ini`.

    backend                 enum: gpg (the default) or secret-tool
    backend_set             whether [storage] gave it
    gpg_recipient           the key state files are encrypted to
    refresh_before_expiry   seconds, default 90
    refresh_set             whether [general] gave it
    http_listen             "host:port" or NULL
    accounts, n_accounts    the [account.<name>] sections, in file order

`ring_config_init` gives the defaults; `ring_config_free` frees
everything, wiping `client_secret`, and leaves an empty config.

## struct ring_account

One `[account.<name>]` section. Every string is NULL when not set.

    name                    letters, digits, @ . _ + -; up to 64; not
                            starting with "." (it names state files)
    provider                google, yahoo or none
    kind                    oauth2 or password; the default is the
                            provider's, or oauth2 without one
    kind_set                whether the section gave it
    scopes_preset           whether the scopes came from the provider
    auth_uri, token_uri     https:// with a host and no #fragment
    client_id               or client_id_cmd: exactly one
    client_secret           or client_secret_cmd: at most one; secret
    scopes                  space-separated
    redirect_uri            http://localhost or http://127.0.0.1, with
                            an optional port and path
    login_hint              no spaces
    refresh_before_expiry   seconds, or -1 to use [general]

A password account has a kind, a provider if you like, and nothing else:
any other key in this list is an error, and so is a `password` key in any
account.

The `presets` table in `src/config.c` holds what each provider publishes,
with the pages it came from. `apply_provider` fills it in after the parse,
so the order of the lines does not matter. It sets `auth_uri` and
`token_uri`, which such an account may not set itself, and `scopes` when
the account gives none. Yahoo has no OAuth2 values, so `kind = oauth2` is
refused there.

`ring_account_refresh` gives the lead time that applies.

## Reading a config

`ring_config_load` opens the file once, checks it is a regular file of at
most 64 KiB, reads it into one buffer of exactly that size, parses it with
`tam_ini_parse_string` and wipes the buffer. The permission check on a
file holding a `client_secret` uses the same open file, so a file swapped
between the check and the read cannot slip through. libtam's parser
clears its own copy of the text.

The parse callback checks each value as it arrives, so an error names its
line. Checks that need the whole account (both endpoints present, one
`client_id` form, not both secret forms) run after the parse and name the
account.

## struct ring_token_response

What a token endpoint sent (`src/json.h`): `access_token`,
`refresh_token`, `token_type`, `scope`, `error`, `error_description`,
`expires_in` and `interval` (with flags for whether each number came).
The reader checks the whole text as JSON: at most 64 KiB and 16 levels
deep, no control characters or `\u0000` in strings, valid surrogate
pairs, no repeated member it keeps. `expires_in` must be a whole number
of seconds up to ten years, as a number or a string of digits. Members
it does not keep are checked and skipped. Every string it builds is
wiped before it is freed.

## struct ring_token and the state file

One account's tokens or app password (`src/record.h`):

    password                       secret; set only for a password account
    access_token, refresh_token    secrets
    token_type                     always "Bearer"
    scope                          what the provider granted
    expires_at                     Unix time; 0 when no expiry was given
    obtained_at                    Unix time of the response

`ring_token_from_response` builds a new record from a response: it keeps
the old `refresh_token` (and `scope`) when the response has none, and
refuses an error response, a missing `access_token` or a token type
other than Bearer.

Before encryption the record is plain text, one `name=value` per line,
first `tam-ring-state=1`. Parsing refuses an unknown or repeated name,
a missing `expires_at` or `obtained_at`, and an unended line. A record
holds an `access_token` or a `password`, never both; a password record has
no other text and `expires_at=0`. A tam-ring before 0.4.6 refuses a
password record as having an unknown name.

`ring_password_check` says what a password may be: 1 to 1024 bytes, no
control characters. The store and both ways of reading one use it.

## Reading a password

`src/password.c` reads into buffers of a fixed size and wipes them. On a
terminal it opens `/dev/tty`, turns echo off and checks that it is off
before asking. It also turns off Ctrl+Z, which would throw away what was
typed and could leave the shell without echo. libtam restores the terminal
if a signal ends the program. While a password is in memory the process
cannot be dumped to a core file.

## The store

`struct ring_store` is a state directory and a `struct ring_crypt`.

    <state>/<account>.lock    flock'd by tam_fs_lock; never replaced
    <state>/<account>.state   the gpg-encrypted record, mode 0600

`ring_store_open` makes the directory with mode 0700 and refuses one
owned by someone else or open to group or others. `ring_store_lock`
waits up to a deadline (20 seconds by default) and names the busy
account when it gives up. `ring_store_read` and `ring_store_write` are
called with the lock held; the write replaces the state file with
`tam_fs_write_atomic`, so a crash leaves the old record or the new one.

## struct ring_crypt

Two functions and their settings: `encrypt` and `decrypt` take bytes and
return a new buffer. The gpg backend runs `gpg --batch --quiet --no-tty
--encrypt --recipient <gpg_recipient>` and `gpg --batch --quiet --no-tty
--decrypt`, with the data on stdin and stdout and a 60 second deadline.
The tests use their own cipher through the same struct.

## struct ring_pkce and the state

    verifier, challenge     both RING_PKCE_LEN (43) characters, plus NUL

A verifier, or a state, is 32 random bytes from `tam_random_bytes`
(getrandom, no fallback) written as base64url without padding:
`tam_b64_encode` with `+` as `-`, `/` as `_` and the `=` dropped. The
challenge is the base64url of the verifier's SHA-256 (`tam_sha256`), so
the RFC 7636 appendix B vector passes (`tests/test_pkce.c`).

`ring_pkce_challenge` refuses a verifier outside 43 to 128 unreserved
characters, never repeating it in the message. `ring_pkce_free` wipes
the verifier and empties the struct; `ring_state_matches` compares the
callback's state with `tam_timingsafe_eq`, after a length check.

## struct ring_listen and struct ring_callback

    fd          the listening socket, or -1
    address     "127.0.0.1:43210" or "[::1]:43210", for redirect_uri
    path        the callback path from redirect_uri, "/" by default

`ring_listen_open` binds loopback only (`127.0.0.1`, `localhost` or
`::1`). `http_listen`, when set, gives the address and port; otherwise
an explicit `redirect_uri` port is used, and otherwise the kernel picks
one (port 0). The socket is created with `SOCK_CLOEXEC` and
`SO_REUSEADDR`, which does not let a second listener share the port, and
it is closed when a wait returns, so nothing can take the port in
between.

`ring_listen_wait` polls until the deadline, accepts a connection, and
reads the request line and headers into an 8192-byte buffer. Only a GET
on the `redirect_uri` path is a callback. Another path (a favicon), a
bad query escape, a missing `code`, or a method other than GET gets a
400, 404 or 431 page and the wait goes on. A callback whose `state` is
missing or does not match ends the flow with
`RING_LISTEN_STATE_MISMATCH` and a 400 page, so a forged request cannot
make the user wait out the deadline. A matching callback with `error`
returns `RING_LISTEN_OAUTH_ERROR`; one with `code` returns
`RING_LISTEN_OK`, and `ring_callback_free` wipes the code.

Query values are form-decoded (`+` as a space, `%XX` bytes, a NUL
refused) and each callback key may appear once. The pages are fixed
text and reflect nothing from the request.

## The authorization URL

`ring_auth_url` builds the URL in one buffer of exactly its final size,
at most `RING_AUTH_URL_MAX` (16 KiB). It uses `?` or `&` after
`auth_uri` as needed and percent-encodes each value (RFC 3986, uppercase
hex, unreserved bytes unchanged). It sends `response_type=code`,
`client_id`, `redirect_uri`, `scope` (when set), `state`, the S256
`code_challenge` and method, and `login_hint` unless `--nohint`. Neither
`client_secret` nor the verifier goes into the URL.

`redirect_uri` is built from the address and path that
`ring_listen_open` reports, so its port is the one actually bound,
whether the kernel chose it or `http_listen` named it.

`ring_authorize` makes PKCE and `state`, binds the listener, prints the
URL once and flushes it, then waits. A received code is wiped and no
token is stored until 0.3.4. A timeout, a state mismatch or a provider
error is reported on stderr with status 1; provider text is limited to
printable characters before it is shown.

## ring_http_post_form

Writes a curl config file into one buffer of exactly its size: `url`,
one `data-urlencode = "name=value"` per field, and an `Accept` header,
with `"` and `\` escaped and control characters refused. curl runs as
`curl --disable --config - --silent --show-error --proto =https
--proto-redir =https --max-time N --write-out "\n%{http_code}"` with that
config on stdin. The result is one of:

    RING_HTTP_OK          a response: its HTTP status and body
    RING_HTTP_TRANSPORT   no response (network, TLS, timeout, status 000)
    RING_HTTP_LOCAL       tam-ring's own failure (bad input, no curl)

The body is copied out exactly and both buffers are wiped, as is every
copy libtam makes (`wipe` in `tam_exec_opts_t`).

## Paths

    config   tam_xdg_path(TAM_XDG_CONFIG, "tam-ring", "tam-ring.ini")
             $XDG_CONFIG_HOME/tamlinux/tam-ring/tam-ring.ini
    state    tam_xdg_path(TAM_XDG_STATE, "tam-ring", NULL)
             $XDG_STATE_HOME/tamlinux/tam-ring/

`printenv` creates neither; the store makes the state directory when a
command first writes a record.

## Exit status

    0   done
    1   a config or runtime error, explained on stderr
    2   a usage error
