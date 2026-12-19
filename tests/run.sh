#!/usr/bin/env bash
# Host tests and firmware image checks. Run from the project root.
set -euo pipefail
out=${1:?Pass the directory containing fw.elf, fw.hex and fw.bin}
tmp=$(mktemp -d)
trap 'rm -f "$tmp/ir_flash"; rmdir "$tmp"' EXIT
python3 tools/verify_firmware.py "$out"
for test in tests/*.py; do
    echo "TEST $test"
    python3 "$test"
done
echo 'TEST tests/ir_flash.c'
gcc -std=c11 -fsanitize=undefined,address -no-pie -fno-sanitize-recover=all tests/ir_flash.c -o "$tmp/ir_flash"
"$tmp/ir_flash"
for test in IR/ir_test.js tests/gzip.js IR/ir_browser_test.js IR/ir_ac_test.js; do
    echo "TEST $test"
    case "$test" in
        tests/gzip.js|IR/ir_ac_test.js) node "$test" "$out/fw.bin" ;;
        *) node "$test" ;;
    esac
done
echo 'All host tests passed.'
