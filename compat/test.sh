#!/usr/bin/env bash
set -euo pipefail
repo=$(cd "$(dirname "$0")/.." && pwd)
serial=${1:?Usage: compat/test.sh ADB_SERIAL}
binary="$repo/build/compat-release/cleanup_test"
[ -f "$binary" ] || { echo 'Run compat/build.sh first.' >&2; exit 1; }
stage="/data/local/tmp/neo-compat-test-$$-$RANDOM"
cleanup() {
    adb -s "$serial" shell "su -c 'rm -rf $stage'" >/dev/null 2>&1 || true
}
trap cleanup EXIT
adb -s "$serial" shell "mkdir '$stage'"
adb -s "$serial" push "$binary" "$stage/cleanup_test"
adb -s "$serial" shell "su -c 'chmod 755 $stage/cleanup_test && $stage/cleanup_test $stage'"
