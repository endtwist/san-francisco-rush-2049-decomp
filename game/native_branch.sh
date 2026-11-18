# game/native_branch.sh -- sourced by the suites (POSIX sh / bash).
#
# On the native branches (plans/native-conversion.md, "Coexistence") game/ holds end-state code: a converted function reads the native
# globals of game/native/types.h, not the RDRAM mirror, and each is verified on its own (tools/native/diffcheck, mutation) against
# main's version. The whole game switches to native state once, at final integration. Until then a tree that contains converted
# functions cannot run a suite that links or plays the production ports on the emulated mirror (the converted file needs the native
# state that nothing fills outside the harness thunks): that suite says
#
#       SKIP native branch: deferred to switch (<what>)
#
# and does not fail. Suites and stages that do not link a converted function still run.
#
#   native_mixed             exit 0 when this tree has a converted function (a game/*.c outside game/native that includes native/types.h)
#   native_defer WHAT        print the SKIP line
#   native_defer_suite WHAT  print the SKIP line and exit 0 when the tree is mixed (put at the top of a suite's test.sh)
#   GC_NATIVE_FORCE_RUN=1    run the deferred suites anyway (to see them fail)

native_mixed() {
    [ -n "${GC_NATIVE_FORCE_RUN:-}" ] && return 1
    _nb_root=${GC_TREE:-$(cd "$(dirname "$0")/.." && pwd)}
    [ -d "$_nb_root/native" ] || return 1
    if [ -z "${_NB_MIXED:-}" ]; then
        if grep -rl --include='*.c' 'native/types\.h' "$_nb_root" 2>/dev/null | grep -v "^$_nb_root/native/" | grep -q .; then
            _NB_MIXED=1
        else
            _NB_MIXED=0
        fi
    fi
    [ "$_NB_MIXED" = 1 ]
}

native_defer() {
    echo "SKIP native branch: deferred to switch ($1)"
}

native_defer_suite() {
    if native_mixed; then
        native_defer "$1"
        exit 0
    fi
}
