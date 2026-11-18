#!/bin/sh
# tools/native/unblock.sh -- regenerate the schedule and the four tables it reads, in dependency order:
#   callee_interfaces.py  -> callee_interfaces.tsv   (what each address-taking host / ROM-only callee becomes)
#   opaque_rules.py       -> opaque_classes.tsv, opaque_globals.tsv, opaque_hand.tsv   (mechanical rewrites vs hand rewrites)
#   pointer_typing.py     -> pointer_types_extra.tsv, pointer_untyped.tsv, game/native/ptr_placeholders.h
#   schedule.py           -> schedule.tsv, schedule.md
# (design_decisions.tsv is written by hand: what each DMA / cache / overlay unit becomes.)
set -e
H=$(cd "$(dirname "$0")" && pwd)
python3 "$H/callee_interfaces.py"
python3 "$H/opaque_rules.py"
python3 "$H/pointer_typing.py"
python3 "$H/schedule.py" >/dev/null
sed -n 1,25p "$H/schedule.md"
