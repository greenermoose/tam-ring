#!/bin/sh
# What does a browser do to saved logins when the password store misbehaves?
#
#   browser_store.sh BROWSER FAKE_SECRETS COOKIE_SERVER [CASE...]
#
# Build the two helpers first; make test does not run this:
#   cc -D_DEFAULT_SOURCE -o fake_secrets tests/fake_secrets.c \
#      $(pkg-config --cflags --libs dbus-1)
#   cc -D_DEFAULT_SOURCE -o cookie_server tests/cookie_server.c
#
# Run it in a throwaway container or account: it needs dbus-run-session,
# secret-tool, sqlite3 and openssl. It makes a profile holding one cookie and
# one password, then for each case opens a copy of it twice: with the store in
# that state, and again with a healthy store. Cases are fake_secrets modes,
# and none (no store), empty (a store that lost its entries), basic (the
# browser is told to use no store), and started and started-late (D-Bus starts
# the store when the browser asks, at once or after 5 s).
set -u
browser=$1 fake=$2 server=$3
shift 3
[ $# -gt 0 ] || set -- ok none basic empty nocollection locked late hang cancel \
	die-prompt locked-empty error noreply slow slower die-search die-read \
	started started-late
export browser fake url=http://127.0.0.1:8000/
wait_max=${WAIT_MAX:-40}
export wait_max
t=$(mktemp -d)
export t HOME="$t/home" XDG_RUNTIME_DIR="$t/run"
mkdir -m 700 "$HOME" "$XDG_RUNTIME_DIR"
"$server" 8000 &
server_pid=$!
trap 'kill $server_pid 2>/dev/null; [ -n "${KEEP:-}" ] || rm -rf "$t"' EXIT

# open.sh DIR MODE PATH LABEL: one browser start on its own D-Bus session.
cat >"$t/open.sh" <<'END'
d=$1 mode=$2 path=$3 label=$4 store=gnome-libsecret pid=
case $mode in
none) ;;
basic) store=basic ;;
started*) ;;
*)	"$fake" "$mode" "$d/state" 2>"$d/$label.calls" &
	pid=$!
	n=0
	until dbus-send --session --print-reply --dest=org.freedesktop.DBus / \
		org.freedesktop.DBus.NameHasOwner string:org.freedesktop.secrets | grep -q 'boolean true'; do
		n=$((n + 1)); [ $n -lt 100 ] || exit 9; sleep 0.05
	done ;;
esac
now() { awk "{print int(\$1 * 1000)}" /proc/uptime; }
begin=$(now)
timeout "$wait_max" "$browser" --headless=new --password-store=$store --user-data-dir="$d/profile" \
	--dump-dom "$url$path" >"$d/$label.page" 2>"$d/$label.err"
echo "$? $(($(now) - begin))" >"$d/$label.end"
[ -z "$pid" ] || kill "$pid" 2>/dev/null
exit 0
END
open_browser() {
	services=$1/data/dbus-1/services
	mkdir -p "$services"
	rm -f "$services"/*
	wait_first=0
	[ "$2" != started-late ] || wait_first=5
	case $2 in started*)
		printf '[D-BUS Service]\nName=org.freedesktop.secrets\nExec=/bin/sh -c "sleep %s; exec %s ok %s 2>%s"\n' \
			"$wait_first" "$fake" "$1/state" "$1/$4.calls" >"$services/fake.service" ;;
	esac
	XDG_DATA_HOME=$1/data dbus-run-session -- sh "$t/open.sh" "$@" >/dev/null 2>&1
}
page() { grep -oE 'KEPT|ABSENT' "$1" || echo "no page"; }
sql() { sqlite3 "$1" "$2" 2>&1; }
cookie_row() { sql "$1/profile/Default/Cookies" "select substr(encrypted_value,1,3) from cookies where name='tamtest'"; }

# The key made from the store's secret, in hexadecimal.
key() {
	cp "$1/state" "$1/state.read"
	secret=$(dbus-run-session -- sh -c '"$fake" ok "$1/state.read" 2>/dev/null & sleep 0.3; secret-tool lookup application chromium; kill $!' _ "$1" 2>/dev/null)
	[ -n "$secret" ] || return 1
	openssl kdf -binary -keylen 16 -kdfopt digest:SHA1 -kdfopt pass:"$secret" -kdfopt salt:saltysalt \
		-kdfopt iter:1 PBKDF2 | od -An -tx1 | tr -d ' \n'
}
iv=20202020202020202020202020202020
password_row() {
	hex=$(sql "$1/profile/Default/Login Data" "select hex(password_value) from logins where username_value='fred'")
	[ -n "$hex" ] || { echo GONE; return; }
	k=$(key "$1") || { echo "row kept, no key"; return; }
	sql :memory: "select writefile('$1/blob', x'${hex#763131}')" >/dev/null
	plain=$(openssl enc -d -aes-128-cbc -K "$k" -iv $iv -in "$1/blob" 2>/dev/null)
	[ "$plain" = hunter2 ] && echo readable || echo "row kept, UNREADABLE"
}

base=$t/base
mkdir "$base"
open_browser "$base" ok set make
open_browser "$base" ok "" check
k=$(key "$base") || { echo "the browser stored no key:"; cat "$base"/*.calls "$base/make.err"; exit 1; }
hex=$(printf hunter2 | openssl enc -aes-128-cbc -K "$k" -iv $iv | od -An -tx1 | tr -d ' \n')
sql "$base/profile/Default/Login Data" "insert into logins (origin_url, action_url, username_element,
	username_value, password_element, password_value, signon_realm, date_created, blacklisted_by_user, scheme)
	values ('$url', '$url', 'u', 'fred', 'p', x'763131$hex', '$url', 13400000000000000, 0, 0)"
echo "start: cookie $(page "$base/check.page") as $(cookie_row "$base"), password $(password_row "$base")"
[ -z "${KEEP:-}" ] || cp "$base/make.calls" "$KEEP/make.calls"

one() {
	c=$1 d=$t/$1 mode=$1
	cp -r "$base" "$d"
	[ "$c" != empty ] || { rm "$d/state"; mode=ok; }
	open_browser "$d" "$mode" "" bad
	row=$(cookie_row "$d")
	during=$(page "$d/bad.page")
	changed=no
	[ "$c" = empty ] || [ "$(cksum <"$d/state")" = "$(cksum <"$base/state")" ] || changed=YES
	[ "$c" != empty ] || cp "$base/state" "$d/state"
	open_browser "$d" ok "" good
	read -r rc ms <"$d/bad.end"
	printf '%-13s exit %-3s %6s ms | cookie %-7s row %-4s key changed %-3s | then healthy: cookie %-7s password %s\n' \
		"$c" "$rc" "$ms" "$during" "${row:-GONE}" "$changed" "$(page "$d/good.page")" "$(password_row "$d")"
	[ -z "${KEEP:-}" ] || for f in "$d"/bad.*; do cp "$f" "$KEEP/$c.${f##*/}"; done
}
running=0
for c; do
	one "$c" &
	running=$((running + 1))
	pids="${pids:-} $!"
	if [ $((running % ${JOBS:-5})) -eq 0 ]; then
		# shellcheck disable=SC2086
		wait $pids
		pids=
	fi
done
# shellcheck disable=SC2086
[ -z "${pids:-}" ] || wait $pids
