#!/bin/sh
# tools/port2/loop/asm.sh NAME — print the ROM disassembly of a game function
# from SFRush2049-decomp/asm/us/blob/*.s (read-only).
ROOT=$(cd "$(dirname "$0")/../../.." && pwd)
for f in "$ROOT"/SFRush2049-decomp/asm/us/blob/blob_*.s; do
  awk -v n="$1" '$0 ~ "^"n":$" {p=1} p && /^\.section/ && !($0 ~ n) {exit} p' "$f"
done
