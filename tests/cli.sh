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

# Only libc is linked dynamically.
if [ "${TAM_RING_SANITIZE:-}" != 1 ] && command -v readelf >/dev/null; then
	needed=$(readelf -d "$bin" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p')
	case $needed in
	libc.so.*) ;;
	*) fail "linked libraries: $needed" ;;
	esac
fi

if [ "$failures" -ne 0 ]; then
	echo "cli.sh: $failures failure(s)" >&2
	exit 1
fi
echo "cli.sh: all passed"
