#!/bin/sh
# Run test_polkit_session on a private bus that stands in for the system bus.
#   polkit_session.sh TEST_BINARY USERS_DIR
set -eu
if ! command -v dbus-run-session >/dev/null 2>&1; then
	echo "polkit_session.sh: skipped, dbus-run-session is not installed"
	exit 0
fi
rm -rf "$2"
mkdir -p "$2"
exec dbus-run-session -- sh -c \
	'DBUS_SYSTEM_BUS_ADDRESS=$DBUS_SESSION_BUS_ADDRESS exec "$1"' _ "$1"
