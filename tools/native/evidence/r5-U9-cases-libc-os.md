# Round 5, task U9-cases-libc-os: seeds and diffcheck runs for the libc and os shims (branch native/test-U9-cases-libc-os-r4)

Task: the 8 functions of U9-cases-libc-os (memchr, memcpy, memset, strlen, strcat, osGetThreadId, osScAddClient, osSetEventMesg) plus the
NOCASES functions round 5 left unassigned in this subsystem (vsprintf with __ecvt_internal, __round_helper, modf). Seeds are
`tools/native/targeted/r5_<function>.py` (helpers `r5_u9_lib.py`, `r5_u9_fmt_lib.py`; `seed_cases.py` takes double arguments; `dc_headers.tsv` has the
dc-inline row for vsprintf). Entry-only seeds: the reference records the results. No code under test was changed.

Runs: `diffcheck --recorded-only` (seeded + recorded cases), `--perturb 24` against the reference tree of native/loop, and `--mutate --per 12 --archive`
on a 3,000-case sample (targeted cases first, perturbed cases to fill). `-t 2 -j 1`. A perturbed set that does not finish in 600 s (harness
timeout) is replayed in chunks of 9,000 cases. Archive: `tools/port/data/mutation/native-handports.json` and `wave1.json`.

Harness change (tools, not code under test): `tools/native/dc.py` mutation looks up the native routine `nat_<name>` (leading underscores
dropped) when the target has no `pp_`/plain definition; without it modf, __round_helper and __ecvt_internal could not be mutated (registry thunks in
runtime/shims/gen/vsprintf.c call nat_modf, nat_round_helper, nat_ecvt_internal).

## Numbers (measured)

| function | seeded+recorded cases | perturbed set | mutation (executed sites) |
|---|---|---|---|
| strlen | 2 of 336 FAIL | 50 of 7,934 FAIL | 1/1 killed (2 sites), 7 cases left out |
| memchr | 1,645 PASS | 890 of 25,319 FAIL | 2/2 killed |
| memcpy | 1,191 PASS | 60 of 4,776 FAIL | 1/1 killed |
| memset | 464 PASS | 89 of 10,306 FAIL | 1/1 killed |
| strcat | 1,438 PASS | 8,672 + 8,813 + 8,829 + 7,464 cases in 4 chunks, all PASS | 2/2 killed |
| osGetThreadId | 12 of 185 FAIL | 80 of 1,857 FAIL | no executed site (4 code lines) |
| osScAddClient | 119 of 120 FAIL | 2,298 of 2,299 FAIL | no executed site |
| osSetEventMesg | 5 of 269 FAIL | 705 of 4,501 FAIL | no executed site |
| modf | 1,719 PASS | 5 chunks (8,379 + 8,347 + 8,348 + 8,430 + 4,911) all PASS | 9/12 = 75% |
| __round_helper | 2,213 PASS | 6 chunks, 276 / 280 / 279 / 389 / 414 / 380 FAIL of ~8,600 each | 12/12 |
| __ecvt_internal | 4,560 PASS | 6 chunks, 55 / 56 / 112 / 135 / 92 / 35 FAIL | 12/12 |
| vsprintf | 139 of 3,343 FAIL | 6 chunks, 919 / 1,049 / 749 / 1,915 / 1,076 / 153 FAIL | no executed site in a nat_vsprintf definition the harness can name |

Perturbed variants produced: strlen 8,040; memchr 26,410; memcpy 4,242; memset 10,291; strcat 34,512; modf 41,256; __round_helper 52,451;
__ecvt_internal 45,809; vsprintf 45,819; osGetThreadId 3,353; osSetEventMesg 5,780. osScAddClient: no perturbation (its direct callees
0x80000950 __scHandleRSP, 0x80000ACC __scHandleRDP, 0x80000BA4 __scTaskReady are hand ports without a harness registry entry).

## Failures (reported, not fixed)

- strlen, 2 recorded cases (336): native returns 1, the reference recorded 2 (50 perturbed variants the same way).
- osGetThreadId, 12 of 185 seeded cases: native returns 0, recorded 1, 2, 4, 5 ... (80 perturbed the same way): the native routine does not return the
  recorded thread id for these inputs.
- osScAddClient, 119 of 120 cases: 75 `fault: dc_thunk: a record in the caller's frame`; the others differ in words of the scheduler record
  (unk_8019E03C+0x4C8 ..., a stray write of 0x8019E508 and 0x8019E50C that the original never touches).
- osSetEventMesg: 5 recorded/seeded cases crash (signal 11); perturbed: 524 `native array index out of range`, 166 `nat_cell: not a word of the stack`,
  15 crashes.
- memchr (perturbed): 890 variants `fault: memchr: negative count (0xFFFFFFFF)`: the reference treats the count as unsigned.
- memcpy: 60 perturbed variants crash (signal 6). memset: 52 crash (signal 6), 37 write words of the destination that differ from the recording
  (27 of them also a stray write at unk_80118EE4).
- vsprintf, 139 of 3,343 seeded cases: the byte-wise tail writes differ from the recording in the last word written (for example native has A5A5A5A5 where the
  recording has 00A5A5A5, and 01000000 where the recording has 00000001: the last partial word of the output differs); 5,861 of the
  perturbed variants fail the same way.
- __round_helper (perturbed): 2,018 failures in the 6 chunks, 30 of them `nat_cell: not a word of the stack`, the rest word
  differences; __ecvt_internal (perturbed): 485 failures, mixed return/word differences and 4 crashes (signal 5).
- Mutation: modf's 3 survivors are lines 112 (`x > 0.0` to `>=`: only x = +0, same result), 113 (`ax >= 2^52` to `>`: at 2^52 the else branch returns
  the same), 124 (`x - t` to `x + t`: x - t == 1.0 never holds after the floor fix); the harness counts equivalents only by identical object code, so
  the archive shows 9/12. vsprintf: no mutation possible with the harness (the body is nat_format, not nat_vsprintf).
- Cases left out of mutant runs because they fail with unmutated code: strlen 7, memchr 55, memcpy 22, memset 15, osGetThreadId 71, osScAddClient
  2,298, osSetEventMesg 358, __round_helper 26, vsprintf 139.

Not done: passing runs for strlen, osGetThreadId, osScAddClient, osSetEventMesg, memchr, memcpy, memset (perturbed), vsprintf, __round_helper,
__ecvt_internal (perturbed): each needs a code fix by the owner of the function, listed above with the failing input class.
