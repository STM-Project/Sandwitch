#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
base=$PWD
work=$(mktemp -d)
cd "$work"
tar xzf "$base/upstream.tar.gz" --strip-components=1
sed -i '1i void recordPulse(bool, uint32_t, uint32_t);' test/IRsend_test.h
sed -i '1i #include <stdint.h>' test/IRsend_test.h
sed -i '/IRtimer::add(usec);/a\    recordPulse(false, usec, _freq_unittest);
 /IRtimer::add(time);/a\    recordPulse(true, time, _freq_unittest);' test/IRsend_test.h
cp "$base/bridge.cpp" .
echo "$work"
export CXX="$WASI_SDK_PATH/bin/clang++"
printf '%s\n' src/*.cpp bridge.cpp | xargs -P 5 -n1 "$CXX" -std=c++17 -Oz -fno-exceptions -DUNIT_TEST -Isrc -Itest -c
"$CXX" *.o -mexec-model=reactor -Wl,-z,stack-size=4194304 -Wl,--strip-all -Wl,--export=generate,--export=timings,--export=carrier,--export=protocol,--export=lastProtocol,--export=variant -o "$base/generators.wasm"
cd "$base"
node pack.js "$work/SupportedProtocols.md"
