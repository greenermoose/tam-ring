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

# Linked libraries check: only libc (glibc, Void musl, or Alpine musl),
# optional libm (folded into libc on musl), and libdbus-1
# (zero GTK/GLib/GIO/Qt/GNOME).
if [ "${TAM_RING_SANITIZE:-}" != 1 ] && command -v readelf >/dev/null 2>&1; then
	rc=0
	LC_ALL=C readelf -d "$bin" >"$t/dynamic" || rc=$?
	if [ "$rc" -ne 0 ]; then
		fail "readelf -d exited $rc for tam-ring-polkit"
	else
		needed=$(sed -n 's/.*(NEEDED)[^[]*\[\([^]]*\)\].*/\1/p' "$t/dynamic")
		if [ -z "$needed" ]; then
			fail "readelf found no dynamic dependencies for tam-ring-polkit"
		else
			libc_count=0
			while IFS= read -r lib; do
				if printf '%s\n' "$lib" |
					LC_ALL=C grep -Eq '^(libc\.so|libc\.so\.[0-9]+|libc\.musl-[A-Za-z0-9_-]+\.so\.[0-9]+)$'; then
					libc_count=$((libc_count + 1))
				elif printf '%s\n' "$lib" | LC_ALL=C grep -Eq '^libm\.so\.[0-9]+$'; then
					:
				elif printf '%s\n' "$lib" | LC_ALL=C grep -Eq '^libdbus-1\.so\.[0-9]+$'; then
					:
				else
					fail "unexpected linked library in tam-ring-polkit: $lib"
				fi
			done <<EOF
$needed
EOF
			[ "$libc_count" -eq 1 ] ||
				fail "expected exactly one libc dependency in tam-ring-polkit, got $libc_count: $needed"
		fi
	fi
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
		# The prompt card covers the middle of the 1280x720 output.
		middle() { XDG_RUNTIME_DIR="$rt" "$TAM_PANE" msg -S "$rt/tam-pane/$sock.sock" pixel 640 360 2>/dev/null; }
		blank=""
		n=0
		while [ -z "$blank" ] && [ "$n" -lt 100 ]; do
			blank=$(middle) || sleep 0.05
			n=$((n + 1))
		done
		[ -n "$blank" ] || fail "headless tam-pane did not report a pixel: $(cat "$t/pane.err")"
		XDG_RUNTIME_DIR="$rt" WAYLAND_DISPLAY="$sock" \
			"$bin" --preview >"$t/ui.out" 2>"$t/ui.err" &
		ui_pid=$!
		shown=""
		n=0
		while [ "$n" -lt 100 ] && kill -0 "$ui_pid" 2>/dev/null; do
			now=$(middle)
			if [ -n "$now" ] && [ "$now" != "$blank" ]; then shown=1; break; fi
			sleep 0.05
			n=$((n + 1))
		done
		if [ -z "$shown" ]; then
			fail "--preview did not show its prompt under headless tam-pane: $(cat "$t/ui.err")"
			kill -TERM "$ui_pid" 2>/dev/null || :
		fi
		# At logout the compositor can close before the agent gets SIGTERM.
		kill -TERM "$pane_pid" 2>/dev/null || :
		wait "$ui_pid"
		rc=$?
		[ -z "$shown" ] || [ "$rc" -eq 0 ] ||
			fail "the compositor closing made tam-ring-polkit exit $rc, expected 0: $(cat "$t/ui.err")"
		wait "$pane_pid" 2>/dev/null || :
	fi
fi

if [ "$failures" -ne 0 ]; then
	echo "polkit_cli.sh: $failures failure(s)" >&2
	exit 1
fi
echo "polkit_cli.sh: all passed"
