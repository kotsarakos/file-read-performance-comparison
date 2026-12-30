#!/usr/bin/env bash
# Checks that programWithRead and programWithFread read the same bytes, and
# that the irregular method really reads the first and the last byte.
set -uo pipefail
cd "$(dirname "$0")" || exit 1

tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
failures=0
pass() { echo "ok    $1"; }
fail() { echo "FAIL  $1"; echo "      $2"; failures=$((failures + 1)); }

printf '0123456789' > "$tmp/ten"
printf 'abc' > "$tmp/three"
: > "$tmp/empty"
head -c 5000 /dev/urandom > "$tmp/random"

# The checksum is the sum of the byte values read
expect() {
    local name=$1 file=$2 mode=$3 bytes=$4 sum=$5 prog out
    for prog in programWithRead programWithFread; do
        out=$(./$prog "$file" "$mode" 2>&1)
        if [[ "$out" == *"$bytes bytes, $mode, checksum $sum" ]]; then
            pass "$prog: $name"
        else
            fail "$prog: $name" "expected $bytes bytes and checksum $sum, got: $out"
        fi
    done
}

# 0..9 are bytes 48..57: they add up to 525
expect "sequential on a 10-byte file reads it all" "$tmp/ten" sequential 10 525
# Each byte is read twice, from the start and from the end, so 2 x 525
expect "irregular on a 10-byte file reads every byte from both ends" "$tmp/ten" irregular 20 1050
expect "a 3-byte file" "$tmp/three" irregular 6 588
expect "an empty file" "$tmp/empty" sequential 0 0

# The first step of the irregular method must read the last byte, not end of file
out=$(./programWithRead "$tmp/ten" irregular 1)
if [[ "$out" == *"2 bytes, irregular, checksum 105" ]]; then   # '0' + '9' = 48 + 57
    pass "irregular step 1 reads the first and the last byte"
else
    fail "irregular step 1 reads the first and the last byte" "$out"
fi

for mode in sequential irregular; do
    a=$(./programWithRead "$tmp/random" $mode)
    b=$(./programWithFread "$tmp/random" $mode)
    if [ "${a#read(): }" = "${b#fread(): }" ]; then
        pass "read() and fread() agree on random data, $mode"
    else
        fail "read() and fread() agree on random data, $mode" "$a / $b"
    fi
done

for args in "$tmp/ten bogus" "$tmp/ten irregular 0" "$tmp/missing sequential" "$tmp/ten"; do
    read -r -a argv <<< "$args"
    if ./programWithRead "${argv[@]}" >/dev/null 2>&1 || ./programWithFread "${argv[@]}" >/dev/null 2>&1; then
        fail "rejects: ${args//$tmp\//}" "exit status 0"
    else
        pass "rejects: ${args//$tmp\//}"
    fi
done

echo
[ "$failures" -eq 0 ] && echo "All tests passed." || echo "$failures test(s) failed."
exit "$failures"
