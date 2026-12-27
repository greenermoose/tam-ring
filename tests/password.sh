#!/bin/sh
# App password tests for tam-ring: the command, its refusals, and a search
# for the password everywhere it must not be.
#
#   tests/password.sh <tam-ring> <test_password_tty>
#
# Uses temporary XDG directories, a fake gpg and made-up passwords. The
# fake gpg swaps letters, so a password found in a file was never encrypted.
set -u
bin=$(realpath "$1")
tty_test=$(realpath "$2")
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
failures=0
mkdir -p "$t/bin" "$t/home" "$t/tmp"
cat >"$t/bin/gpg" <<EOF2
#!/bin/sh
{ echo "gpg \$*"; env; } >>"$t/children"
stat -c %u /proc/\$PPID/environ >>"$t/owners"
[ ! -e "$t/gpg-fails" ] || exit 2
exec tr 'A-Za-z' 'N-ZA-Mn-za-m'
EOF2
cat >"$t/bin/curl" <<EOF2
#!/bin/sh
echo called >>"$t/curl-called"
exit 1
EOF2
chmod 755 "$t/bin/gpg" "$t/bin/curl"
export PATH="$t/bin:$PATH" HOME="$t/home" TMPDIR="$t/tmp"
export XDG_CONFIG_HOME="$t/config" XDG_STATE_HOME="$t/state"
export TAM_RING_CURL="$t/bin/curl"

fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

# run <status> <stdin text> <args...>; stdout is kept in a variable, so
# the search below reads every file there is.
run() {
	want=$1
	input=$2
	shift 2
	out=$(printf "$input" | "$bin" "$@" 2>"$t/err")
	got=$?
	[ "$got" -eq "$want" ] ||
		fail "tam-ring $* exited $got, want $want: $(cat "$t/err")"
	cat "$t/err" >>"$t/all-errors"
}
says() { grep -qF -- "$1" "$t/err" || fail "stderr lacks '$1': $(cat "$t/err")"; }
prints() { [ "$out" = "$1" ] || fail "stdout is not what was stored"; }

cfgdir="$t/config/tamlinux/tam-ring"
state="$t/state/tamlinux/tam-ring"
mkdir -p "$cfgdir"
cat >"$cfgdir/tam-ring.ini" <<'EOF2'
[storage]
gpg_recipient = TEST-KEY

[account.mail]
kind = password

[account.work]
auth_uri = https://auth.example.com/authorize
token_uri = https://auth.example.com/token
client_id = id-123

[account.yahoo]
provider = yahoo
EOF2

# Nothing stored yet: exit 3 and the command to run.
run 3 '' access mail
says "run tam-ring password mail"
run 0 '' printenv
case $out in *"kind = password
state = none yet"*) ;; *) fail "printenv does not show an empty password account" ;; esac

# Store, print, replace. Only the first line counts, without its ending.
run 0 'LEAKONE abcd efgh\nsecond line\n' password mail
says "password stored for account 'mail'"
prints ""
run 0 '' access mail
prints "LEAKONE abcd efgh"
[ "$(stat -c %a "$state/mail.state")" = 600 ] || fail "the state file is not 0600"
run 0 'LEAKTWO=x#\r\n' password mail
run 0 '' access mail
prints "LEAKTWO=x#"
run 0 'LEAKTHREE' password mail
run 0 '' printenv
case $out in *LEAK*) fail "printenv shows the password" ;; esac
case $out in *"kind = password
state = stored"*) ;; *) fail "printenv does not say one is stored" ;; esac

# Refusals keep the old password.
long=$(printf '%01025d' 0)
run 1 '' password mail
says "is empty"
run 1 '\n' password mail
run 1 'LEAK\001BAD\n' password mail
says "control character"
run 1 'LEAK\000BAD\n' password mail
says "control character"
run 1 "$long" password mail
says "longer than 1024 bytes"
run 0 '' access mail
prints "LEAKTHREE"
# 1024 bytes fit.
run 0 "${long#0}\n" password mail
run 0 '' access mail
prints "${long#0}"
run 0 'LEAKTHREE' password mail

# gpg failing in the middle keeps it too.
: >"$t/gpg-fails"
run 1 'LEAKFOUR\n' password mail
says "gpg failed"
run 1 '' access mail
rm "$t/gpg-fails"
run 0 '' access mail
prints "LEAKTHREE"

# The wrong command for the kind of account is a usage error.
run 2 '' renew mail
says "nothing to renew"
run 2 '' authorize mail
says "run tam-ring password mail"
run 2 'LEAKFIVE\n' password work
says "signs in with OAuth2"
run 2 '' password
says "password needs an account"
run 2 '' password mail extra-word
says "asks for the password itself"
! grep -q extra-word "$t/err" || fail "the extra argument is repeated"
run 1 '' password nobody

# An account changed to OAuth2 does not hand out its old password.
sed 's/^kind = password$/auth_uri = https:\/\/a.example\/a\ntoken_uri = https:\/\/a.example\/t\nclient_id = x/' \
	"$cfgdir/tam-ring.ini" >"$t/changed.ini"
run 3 '' -c "$t/changed.ini" access mail
says "run tam-ring authorize"
prints ""

# A provider that takes only app passwords needs no other line.
run 3 '' access yahoo
says "run tam-ring password yahoo"
run 2 '' authorize yahoo
says "run tam-ring password yahoo"
run 0 'LEAKSIX\n' password yahoo
run 0 '' access yahoo
prints "LEAKSIX"

# While tam-ring holds a secret it is not dumpable, so a crash writes no
# core dump of it. /proc then gives its files to root, which gpg's parent
# shows. Run as root this proves nothing.
undumpable() {
	[ -s "$t/owners" ] || fail "$1: gpg was not run"
	! grep -qvx 0 "$t/owners" || fail "$1: tam-ring could dump core"
	rm -f "$t/owners"
}
rm -f "$t/owners"
run 0 '' access mail
undumpable access
run 0 'LEAKTHREE' password mail
undumpable password

# On a terminal.
"$tty_test" "$bin" "$cfgdir/tam-ring.ini" || fail "test_password_tty"

# No password in any file written, in what gpg was given as arguments or
# environment, or in any message. The control: gpg's swapped text is there.
found=$(grep -rlaE 'LEAK|TTYPASS' "$t")
[ -z "$found" ] || fail "a password is in: $found"
grep -q '^gpg .*--encrypt' "$t/children" || fail "the fake gpg was not used"
grep -qa GGLCNFF "$state/mail.state" || fail "the state file is not from the fake gpg"
[ ! -e "$t/curl-called" ] || fail "a password account used the network"

if [ "$failures" -ne 0 ]; then
	echo "password.sh: $failures failure(s)" >&2
	exit 1
fi
echo "password.sh: all passed"
