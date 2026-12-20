#!/bin/sh
# Regression check: tests/cli.sh and tests/polkit_cli.sh must reject a
# non-zero readelf exit status even when stdout contains a valid (NEEDED)
# libc entry.
set -eu

ring_bin=$1
polkit_bin=$2
version=$3
script_dir=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT HUP INT TERM

mkdir -p "$tmp/bin"
cat >"$tmp/bin/readelf" <<'EOF'
#!/bin/sh
printf ' 0x0000000000000001 (NEEDED)                     Shared library: [libc.so.6]\n'
exit 1
EOF
chmod 755 "$tmp/bin/readelf"

check_script() {
	name=$1
	target_bin=$2
	rc=0
	PATH="$tmp/bin:$PATH" TAM_RING_SANITIZE= TAM_PANE= \
		sh "$script_dir/$name" "$target_bin" "$version" \
		>"$tmp/out" 2>"$tmp/err" || rc=$?
	if [ "$rc" -eq 0 ]; then
		echo "FAIL: $name accepted valid libc line with readelf exit 1" >&2
		exit 1
	fi
	if ! grep -Fq 'readelf -d exited 1' "$tmp/err"; then
		echo "FAIL: $name failed without reporting readelf exit 1:" >&2
		cat "$tmp/err" >&2
		exit 1
	fi
}

check_script cli.sh "$ring_bin"
check_script polkit_cli.sh "$polkit_bin"

echo "readelf_regression.sh: all passed"
