#!/bin/bash
# Builds the private emulator harness into /tmp/m64-hudinput (never touches /tmp/m64ctl).
set -e
D=$(cd "$(dirname "$0")" && pwd); O=/tmp/m64-hudinput
mkdir -p $O/cfg
cp -n /tmp/m64cfg2/* $O/cfg/ 2>/dev/null || true
clang -O2 -I/opt/homebrew/include/mupen64plus -I/opt/homebrew/include -o $O/m64hi $D/m64hi.c
clang -O2 -shared -I/opt/homebrew/include/mupen64plus -I/opt/homebrew/include -o $O/hifakeinput.dylib $D/hifakeinput.c
echo built $O/m64hi $O/hifakeinput.dylib
