#!/bin/bash
# Native rendering only. No MIDI, USB or flash access.
set -euo pipefail
cd "$(dirname "$0")/.."
: "${FM1_BASE:?Set FM1_BASE to the pinned fm1-base checkout}"
work=$(mktemp -d)
cleanup() {
    for file in sanitized bench sanitized.txt native.txt sanitized.signal native.signal; do
        if [[ -f "$work/$file" ]]; then unlink "$work/$file"; fi
    done
    rmdir "$work"
}
trap cleanup EXIT
flags=(-DPLAT_HOST -std=c11 -ffp-contract=off -Iapp -I"$FM1_BASE/include" -Wall -Wextra -Werror)
inputs=(tests/bench.c app/engine.c app/space.c -lm)
"${CC:-cc}" "${flags[@]}" -O1 -fsanitize=address,undefined,float-cast-overflow -fno-sanitize-recover=all "${inputs[@]}" -o "$work/sanitized"
"$work/sanitized" > "$work/sanitized.txt"
echo 'PASS  ASan, UBSan and float-to-integer conversion checks'
"${CC:-cc}" "${flags[@]}" -O2 "${inputs[@]}" -o "$work/bench"
"$work/bench" | tee "$work/native.txt"
# Timings differ. The rendered signal digest and measures must agree.
for pass in sanitized native; do grep -v '^Host timing' "$work/$pass.txt" > "$work/$pass.signal"; done
diff -u "$work/sanitized.signal" "$work/native.signal"
echo 'PASS  Native and instrumented renders match'
