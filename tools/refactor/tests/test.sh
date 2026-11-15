#!/bin/sh
# tools/refactor/tests/test.sh -- rush-rewrite tests (docs/131).
#   tests/test.sh            run
#   tests/test.sh --update   rewrite the *.expected files from the current tool
# Per case: golden output, idempotence (rewriting the output changes nothing),
# and object identity: the case and its rewrite compile (cc, the ported
# production flags) to byte-identical objects (rename: identical sections and
# relocations, only symbol names differ). Plus the engine self-test and a
# negative control (a real change must be seen as a difference).
set -u
HERE="$(cd "$(dirname "$0")" && pwd)"
RF="$(cd "$HERE/.." && pwd)"
GC="$(cd "$RF/../../gamecore" && pwd)"
TOOL="$RF/build/rush-rewrite"
[ -x "$TOOL" ] || "$RF/build.sh" >/dev/null || exit 1
. "$RF/build/rush-rewrite.env"
UPDATE=0; [ "${1:-}" = "--update" ] && UPDATE=1
W="$(mktemp -d "${TMPDIR:-/tmp}/rrtest.XXXXXX")"
INC="-I$GC/ported/rt -I$GC/core -I$GC"
PP_CFLAGS="-O2 -std=gnu11 -fwrapv -ffp-contract=off -fno-strict-aliasing -w"
OD=/opt/homebrew/opt/llvm/bin/llvm-objdump
fail=0
ok()   { printf 'ok   %s\n' "$1"; }
bad()  { printf 'FAIL %s\n' "$1"; fail=1; }
rw() {  # rw IN OUT [tool args...]
  in=$1; out=$2; shift 2
  # shellcheck disable=SC2086
  "$TOOL" --stdout --resource-dir="$resource_dir" --sysroot="$sysroot" \
    --extra-arg=-std=gnu11 $(for i in $INC; do printf -- '--extra-arg=%s ' "$i"; done) "$@" "$in" > "$out"
}
cc_o() {  # cc_o SRC OBJ
  # shellcheck disable=SC2086
  cc $PP_CFLAGS $INC -c "$1" -o "$2"
}

"$TOOL" --selftest >"$W/selftest.log" 2>&1 && ok "engine self-test" || { cat "$W/selftest.log"; bad "engine self-test"; }

for c in casts parens hexfloat stmtexpr macros rename; do
  src="$HERE/cases/$c.c"
  args=""; [ "$c" = rename ] && args="--rename=$HERE/cases/rename.tsv"
  # shellcheck disable=SC2086
  rw "$src" "$W/$c.out.c" $args || { bad "$c: tool failed"; continue; }
  exp="$HERE/cases/$c.expected"
  if [ $UPDATE = 1 ]; then cp "$W/$c.out.c" "$exp"; fi
  if cmp -s "$W/$c.out.c" "$exp"; then ok "$c: golden output"; else bad "$c: golden output"; diff "$exp" "$W/$c.out.c" | head -20; fi
  # idempotence (rename: the map no longer matches anything)
  # shellcheck disable=SC2086
  rw "$W/$c.out.c" "$W/$c.out2.c" $args && cmp -s "$W/$c.out.c" "$W/$c.out2.c" && ok "$c: idempotent" || bad "$c: idempotent"
  cc_o "$src" "$W/$c.a.o" && cc_o "$W/$c.out.c" "$W/$c.b.o" || { bad "$c: compile"; continue; }
  if [ "$c" = rename ]; then
    for s in __text __const __data __cstring; do
      $OD -s -j "$s" "$W/$c.a.o" | tail -n +3 > "$W/a.$s"; $OD -s -j "$s" "$W/$c.b.o" | tail -n +3 > "$W/b.$s"
      cmp -s "$W/a.$s" "$W/b.$s" || { bad "$c: section $s differs"; }
    done
    nm "$W/$c.b.o" | grep -q controller_poll_entry && ! nm "$W/$c.b.o" | grep -q pp_func_800E7038 \
      && ok "$c: same sections, symbols renamed" || bad "$c: symbols"
  elif cmp -s "$W/$c.a.o" "$W/$c.b.o"; then ok "$c: identical object"; else bad "$c: object differs"; fi
done

# negative control: a real change must be detected by the object comparison
sed 's/pp_ld_s32(_t3) | (s32)(held)/pp_ld_s32(_t3) \& (s32)(held)/' "$HERE/cases/stmtexpr.c" > "$W/neg.c"
cc_o "$W/neg.c" "$W/neg.o" && ! cmp -s "$W/neg.o" "$W/stmtexpr.a.o" && ok "negative control: a changed file differs" \
  || bad "negative control"

rm -rf "$W"
[ $fail = 0 ] && echo "refactor tests: PASS" || echo "refactor tests: FAIL"
exit $fail
