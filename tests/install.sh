#!/bin/sh
# Install-layout check: the user unit that make install writes must look for
# tam-ring-polkit in ~/.local/bin and then in the BINDIR it was installed to.
# Usage: tests/install.sh DESTDIR BINDIR
set -u
dest=$1
bindir=$2
unit=$dest${bindir%/bin}/share/systemd/user/tam-ring-polkit.service
failures=0

fail() { echo "FAIL: $*" >&2; failures=$((failures + 1)); }

[ -f "$unit" ] || fail "no unit at $unit"
if [ -f "$unit" ]; then
	grep -q '@BINDIR@' "$unit" && fail "unit still has @BINDIR@"
	exec_lines=$(grep -c '^ExecStart=' "$unit")
	[ "$exec_lines" -eq 1 ] || fail "unit has $exec_lines ExecStart lines"
	line=$(grep '^ExecStart=' "$unit")
	[ "$line" = "ExecStart=tam-ring-polkit" ] ||
		fail "unit starts '$line', expected tam-ring-polkit by name"
	grep -q "^ExecSearchPath=%h/.local/bin:$bindir:" "$unit" ||
		fail "unit does not look in ~/.local/bin and then $bindir"
	mode=$(stat -c %a "$unit")
	[ "$mode" = 644 ] || fail "unit mode $mode, expected 644"
fi
[ -x "$dest$bindir/tam-ring-polkit" ] ||
	fail "$bindir/tam-ring-polkit not installed"

if [ "$failures" -ne 0 ]; then
	echo "install.sh: $failures failure(s)" >&2
	exit 1
fi
echo "install.sh: unit finds $bindir/tam-ring-polkit"
