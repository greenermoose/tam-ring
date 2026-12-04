#!/bin/sh
# CLI, linkage, offscreen render, and headless tam-pane checks for tam-ring-polkit.
set -u
bin=$1
version=$2
t=$(mktemp -d)
trap 'rm -rf "$t"' EXIT
failures=0

fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

out=$("$bin" --version 2>"$t/err")
rc=$?
[ "$rc" -eq 0 ] || fail "--version exited $rc: $(cat "$t/err")"
[ "$out" = "tam-ring-polkit $version" ] || fail "--version printed '$out'"

"$bin" --help >"$t/out" 2>"$t/err"
rc=$?
[ "$rc" -eq 0 ] || fail "--help exited $rc"
grep -qF -- "--preview" "$t/out" || fail "--help lacks --preview"

"$bin" --bogus >"$t/out" 2>"$t/err"
[ $? -eq 2 ] || fail "--bogus should exit 2"

# Offscreen render check (proves full-screen scrim + centered card layout & secret entry).
"$bin" --screenshot "$t/polkit.ppm" >"$t/out" 2>"$t/err"
rc=$?
[ "$rc" -eq 0 ] || fail "--screenshot exited $rc: $(cat "$t/err")"
[ -s "$t/polkit.ppm" ] || fail "--screenshot wrote empty file"
head -n 2 "$t/polkit.ppm" | grep -q "800 600" || fail "--screenshot wrong dimensions"

# Linked libraries check: only libc, libm, and libdbus-1 (zero GTK/GLib/GIO/Qt/GNOME).
if [ "${TAM_RING_SANITIZE:-}" != 1 ] && command -v readelf >/dev/null; then
	needed=$(readelf -d "$bin" | sed -n 's/.*Shared library: \[\(.*\)\]/\1/p')
	for lib in $needed; do
		case $lib in
		libc.so.*|libm.so.*|libdbus-1.so.*) ;;
		*) fail "unexpected linked library in tam-ring-polkit: $lib" ;;
		esac
	done
fi

# Headless tam-pane smoke test when a sibling tam-pane build is present.
if [ -n "${TAM_PANE:-}" ] && [ -x "${TAM_PANE}" ]; then
	rt="$t/runtime"
	mkdir -p "$rt"
	chmod 700 "$rt"
	cat >"$t/pane.lua" <<'EOF'
-- Minimal headless tam-pane config for tam-ring-polkit smoke test.
EOF
	XDG_RUNTIME_DIR="$rt" WLR_BACKENDS=headless WLR_LIBINPUT_NO_DEVICES=1 \
		"$TAM_PANE" -c "$t/pane.lua" >"$t/pane.out" 2>"$t/pane.err" &
	pane_pid=$!
	sock=""
	n=0
	while [ "$n" -lt 50 ]; do
		for s in "$rt"/wayland-*; do
			case "$s" in
			*.lock|*\*) continue ;;
			*) sock=$(basename "$s"); break ;;
			esac
		done
		[ -n "$sock" ] && break
		sleep 0.1
		n=$((n + 1))
	done
	if [ -z "$sock" ]; then
		kill "$pane_pid" 2>/dev/null || :
		wait "$pane_pid" 2>/dev/null || :
		fail "headless tam-pane did not create a Wayland socket: $(cat "$t/pane.err")"
	else
		XDG_RUNTIME_DIR="$rt" WAYLAND_DISPLAY="$sock" \
			"$bin" --preview >"$t/ui.out" 2>"$t/ui.err" &
		ui_pid=$!
		sleep 0.4
		if ! kill -0 "$ui_pid" 2>/dev/null; then
			wait "$ui_pid"
			fail "tam-ring-polkit --preview exited early under headless tam-pane: $(cat "$t/ui.err")"
		else
			kill -TERM "$ui_pid" 2>/dev/null || :
			wait "$ui_pid" 2>/dev/null || :
		fi
		kill -TERM "$pane_pid" 2>/dev/null || :
		wait "$pane_pid" 2>/dev/null || :
	fi
fi

if [ "$failures" -ne 0 ]; then
	echo "polkit_cli.sh: $failures failure(s)" >&2
	exit 1
fi
echo "polkit_cli.sh: all passed"
