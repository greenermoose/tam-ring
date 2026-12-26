#!/bin/sh
# Command-line tests for tam-ring.
#
#   tests/cli.sh <tam-ring binary> <version>
#
# Runs with temporary XDG directories, so nothing outside them is read or
# written. TAM_RING_SANITIZE=1 skips the linked-library check, which a
# sanitizer build fails by design.
set -u
bin=$1
version=$2
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
failures=0
mkdir -p "$t/bin"
cat >"$t/bin/gpg" <<'EOF'
#!/bin/sh
exec cat
EOF
chmod 755 "$t/bin/gpg"
cat >"$t/bin/curl" <<EOF
#!/bin/sh
urls="$t/token-urls"
EOF
cat >>"$t/bin/curl" <<'EOF'
for arg in "$@"; do
	case "$arg" in
	http://127.0.0.1:*|http://localhost:*)
		exec /usr/bin/curl "$@"
		;;
	esac
done
grep '^url' >>"$urls"
printf '{"access_token":"TEST-ACCESS","refresh_token":"TEST-REFRESH","token_type":"Bearer","expires_in":3600}\n200'
EOF
chmod 755 "$t/bin/curl"
export PATH="$t/bin:$PATH"

fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

# run <expected status> <args...>: output in $t/out and $t/err.
run() {
	want=$1
	shift
	HOME="$t/home" XDG_CONFIG_HOME="$t/config" XDG_STATE_HOME="$t/state" \
		"$bin" "$@" >"$t/out" 2>"$t/err"
	got=$?
	[ "$got" -eq "$want" ] || fail "tam-ring $* exited $got, want $want: $(cat "$t/err")"
}

has() { grep -qF -- "$2" "$t/$1" || fail "$1 lacks '$2'"; }
lacks() { ! grep -qF -- "$2" "$t/$1" || fail "$1 shows '$2'"; }

mkdir -p "$t/home"
cfgdir="$t/config/tamlinux/tam-ring"
cfg="$cfgdir/tam-ring.ini"

run 0 --version
[ "$(cat "$t/out")" = "tam-ring $version" ] || fail "--version printed '$(cat "$t/out")'"

run 0 --help
has out printenv
run 2
run 2 frobnicate
has err "unknown command 'frobnicate'"
run 2 --bogus
run 2 -c
run 2 printenv extra

# No config: paths are shown, nothing is created.
run 0 printenv
has out "config = $cfg"
has out "config_found = no"
has out "state_dir = $t/state/tamlinux/tam-ring"
has out "refresh_before_expiry = 90s (default)"
has out "backend = gpg (default)"
has out "gpg_recipient = (not set)"
[ ! -e "$t/state" ] || fail "printenv created the state directory"
[ ! -e "$t/config" ] || fail "printenv created the config directory"

# A config with a secret, closed to others: accepted, secret hidden.
mkdir -p "$cfgdir"
cat >"$cfg" <<'EOF'
[storage]
backend = gpg

[account.work]
auth_uri = https://auth.example.com/authorize
token_uri = https://auth.example.com/token
client_id = id-123
client_secret = SEKRIT-s3cr3t-value
EOF
chmod 600 "$cfg"
run 0 printenv
has out "config_found = yes"
has out "[account.work]"
has out "client_secret = (set, hidden)"
has out "state = none yet"
lacks out "SEKRIT"

# The same file open to others: refused, and the secret is not repeated.
chmod 644 "$cfg"
run 1 printenv
has err "client_secret"
has err "chmod 600"
lacks err "SEKRIT"
lacks out "SEKRIT"

# A bad file names the line and the key.
printf '[general]\ncolour = blue\n' >"$cfg"
run 1 printenv
has err "line 2: unknown key 'colour' in [general]"

# An explicit config must exist. A secret kept in a command is fine in a
# file others can read.
run 1 -c "$t/missing.ini" printenv
cat >"$t/other.ini" <<'EOF'
[account.example]
auth_uri = https://auth.example.com/authorize
token_uri = https://auth.example.com/token
client_id = id-456
client_secret_cmd = pass show oauth/example
EOF
chmod 644 "$t/other.ini"
run 0 -c "$t/other.ini" printenv
has out "config = $t/other.ini"
has out "client_secret_cmd = pass show oauth/example"
run 0 --config="$t/other.ini" printenv

# authorize 0.3.4: print the URL, take a loopback callback, exchange
# the code, and store the token. Fake curl and gpg keep this self-contained.
cat >"$cfg" <<'EOF'
[storage]
gpg_recipient = TEST-KEY

[account.work]
auth_uri = https://auth.example.com/authorize
token_uri = https://auth.example.com/token
client_id = id-123
scopes = mail.read offline_access
redirect_uri = http://127.0.0.1/cb
login_hint = user@example.com
EOF

run 2 authorize
has err "authorize needs an account"
run 2 authorize --nohint
run 2 authorize work extra
has err "authorize takes one account"
run 2 authorize --bogus work
run 1 authorize nobody
has err "no account 'nobody'"
cat >"$t/cmd.ini" <<'EOF'
[account.cmd]
auth_uri = https://auth.example.com/authorize
token_uri = https://auth.example.com/token
client_id_cmd = /definitely/missing/tam-ring-client-id
EOF
run 1 -c "$t/cmd.ini" authorize cmd
has err "client_id_cmd"

wait_url() {
	n=0
	while [ ! -s "$t/out" ] && [ "$n" -lt 50 ]; do
		sleep 0.1
		n=$((n + 1))
	done
	if [ ! -s "$t/out" ]; then
		kill "$pid" 2>/dev/null || :
		fail "authorize printed no URL: $(cat "$t/err")"
		return 1
	fi
}

url_field() {
	sed -n "s/.*[?&]$1=\\([^&]*\\).*/\\1/p" "$t/out"
}

url_port() {
	sed -n 's/.*redirect_uri=http%3A%2F%2F127\.0\.0\.1%3A\([0-9][0-9]*\)%2Fcb.*/\1/p' "$t/out"
}

start_authorize() {
	# Clear these here: a slow (sanitized) child may not truncate them
	# before wait_url runs, and stale output has no port to call back.
	: >"$t/out"
	: >"$t/err"
	TAM_RING_LISTEN_TIMEOUT_MS="${listen_timeout:-}" \
		HOME="$t/home" XDG_CONFIG_HOME="$t/config" XDG_STATE_HOME="$t/state" \
		"$bin" -c "$cfg" authorize "$@" >"$t/out" 2>"$t/err" &
	pid=$!
}

callback() {
	port=$(url_port)
	if [ -z "$port" ]; then
		kill "$pid" 2>/dev/null || :
		fail "no listener port in the URL"
		return 1
	fi
	curl --disable --silent --show-error --max-time 5 --noproxy '*' \
		-o /dev/null "http://127.0.0.1:$port/cb?$1" ||
		fail "callback curl failed: $1"
}

start_authorize work
wait_url
has out "https://auth.example.com/authorize?response_type=code"
has out "redirect_uri=http%3A%2F%2F127.0.0.1%3A"
has out "scope=mail.read%20offline_access"
has out "login_hint=user%40example.com"
lacks out "code_verifier"
state=$(url_field state)
[ -n "$state" ] || fail "no state in the URL"
callback "state=$state&code=test-code"
wait "$pid"; rc=$?
[ "$rc" -eq 0 ] || fail "authorize exited $rc: $(cat "$t/err")"
has err "authorization complete"

# provider = google: the user gives only their own values, and the code
# goes to Google's token endpoint.
cat >"$t/google.ini" <<'EOF'
[storage]
gpg_recipient = TEST-KEY

[account.gmail]
provider = google
client_id = id-123
redirect_uri = http://127.0.0.1/cb
EOF
: >"$t/token-urls"
own_cfg=$cfg
cfg="$t/google.ini"
start_authorize gmail
wait_url
has out "https://accounts.google.com/o/oauth2/v2/auth?response_type=code"
has out "scope=https%3A%2F%2Fmail.google.com%2F&"
callback "state=$(url_field state)&code=test-code"
wait "$pid"; rc=$?
[ "$rc" -eq 0 ] || fail "google authorize exited $rc: $(cat "$t/err")"
grep -qF '"https://oauth2.googleapis.com/token"' "$t/token-urls" ||
	fail "the code went to: $(cat "$t/token-urls")"
[ "$(wc -l <"$t/token-urls")" -eq 1 ] || fail "more than one token request"
run 0 -c "$cfg" access gmail
[ "$(cat "$t/out")" = TEST-ACCESS ] || fail "access gmail printed no token"
cfg=$own_cfg

start_authorize --nohint work
wait_url
lacks out "login_hint="
state=$(url_field state)
callback "state=$state&error=access_denied&error_description=User+denied"
wait "$pid"; rc=$?
[ "$rc" -eq 1 ] || fail "provider error exited $rc: $(cat "$t/err")"
has err "provider refused sign-in: access_denied"
has err "User denied"

start_authorize work
wait_url
callback "state=wrong-state&code=test-code"
wait "$pid"; rc=$?
[ "$rc" -eq 1 ] || fail "state mismatch exited $rc: $(cat "$t/err")"
has err "state did not match"

# 0.3.5: the real authorize listener deadline, shortened only for this test.
listen_timeout=1000
start_authorize work
wait_url
wait "$pid"; rc=$?
[ "$rc" -eq 1 ] || fail "listener deadline exited $rc: $(cat "$t/err")"
has err "no callback before the listener deadline"
unset listen_timeout

# Only libc is linked dynamically (glibc, Void musl, or Alpine musl).
if [ "${TAM_RING_SANITIZE:-}" != 1 ] && command -v readelf >/dev/null 2>&1; then
	rc=0
	LC_ALL=C readelf -d "$bin" >"$t/dynamic" || rc=$?
	if [ "$rc" -ne 0 ]; then
		fail "readelf -d exited $rc"
	else
		needed=$(sed -n 's/.*(NEEDED)[^[]*\[\([^]]*\)\].*/\1/p' "$t/dynamic")
		if [ -z "$needed" ]; then
			fail "readelf found no dynamic dependencies"
		elif [ "$(printf '%s\n' "$needed" | wc -l)" -ne 1 ]; then
			fail "binary links more than one library: $needed"
		elif ! printf '%s\n' "$needed" |
			LC_ALL=C grep -Eq '^(libc\.so|libc\.so\.[0-9]+|libc\.musl-[A-Za-z0-9_-]+\.so\.[0-9]+)$'; then
			fail "linked libraries: $needed"
		fi
	fi
fi

if [ "$failures" -ne 0 ]; then
	echo "cli.sh: $failures failure(s)" >&2
	exit 1
fi
echo "cli.sh: all passed"
