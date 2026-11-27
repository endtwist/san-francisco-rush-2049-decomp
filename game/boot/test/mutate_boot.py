#!/usr/bin/env python3
"""mutate_boot.py [--file SRC.c] [--max N] [--jobs J]

Mutation check of the boot lane's hand ports against oracle_boot (same
method as the race lane's game/race/test/mutate_hand.py, references/car-physics.md):
every mutant of SRC.c (one operator at one site, sites in the code body only,
comments and the #define block excluded) is compiled into a private
oracle_hand and run over CASES; killed = the oracle FAILs (or crashes /
times out). A mutant whose object code is identical to the original's is
EQUIVALENT and not counted. Prints the kill rate and every survivor.

Only the bodies of the functions that have an oracle_boot target are
mutated (FUNCS below); host endpoints and adapters are not under the
oracle. The thread bodies are (batch 15, : stop=ADDR:N cases).
Exit 1 if any file kills < 80%.

Per-function run (batch 15): --funcs F1,F2 --targets T1 --file SRC mutates only those bodies and runs
only those oracle targets.

Env: GC_BUILD_DIR (scratch, default /tmp/boot-build6-game), DUMPS."""
import argparse, concurrent.futures as cf, hashlib, os, re, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
GC = os.path.abspath(os.path.join(HERE, "..", ".."))
BOOT = os.path.join(GC, "boot")
TARGETS = {
    "boot_sched.c": "on_retrace,handle_rsp,handle_rdp,main_cmd,task_ready,task_complete,append_list,exec,yield,schedule,vi_mode_tick,create_sched,th_sc_main",
    "boot_spine.c": "vi_mode_index,lock_init,lock_take,lock_give,game_loop,pad_read,res_request,tick_start,lzss_wrap,inflate_wrap,th_entry,th_boot_main,th_idle,th_main,th_game,th_loader,th_sim",
    "boot_vi.c": "mode_build,time_enable,time_disable,deadline_set,deadline_add",
    "boot_gfx.c": "gfx_init",
    "boot_libultra.c": "si_create,si_get,si_rel,pack_request,pack_read,get_init,get_read,start_read,start_query,get_query,insert_timer,set_timer,timer_int",
    "boot_frontend.c": "fe_startup,fe_start_text,fe_title,fe_pak_check_text,fe_after,fe_after_text,fe_row,fe_seq,fe_menu",
    "boot_menu.c": "fe_menu_enter,fe_menu_update,fe_menu_draw3d,fe_menu_screen,fe_mode_anim",
    "boot_players.c": "fe_players,fe_pl_setup,fe_pl_pads,fe_pl_rows,fe_pl_enter,fe_pl_entry,fe_pl_choose,fe_pl_taken,fe_pl_oth3,fe_pl_oth4,fe_pl_leave,slots_rel,slot_rel",
    "boot_mode.c": "fe_mode,fe_mode_setup,fe_mode_anim,fe_mode_en",
    "audio_adapters.c": "ai_next",
    "boot_inflate.c": "inf_ram",
}
FUNCS = {
    "boot_sched.c": "bs_create_scheduler,bs_main_cmd,bs_on_retrace,bs_handle_rsp,bs_handle_rdp,bs_task_ready,bs_task_complete,bs_append_list,bs_exec,bs_yield,bs_schedule,bs_vi_mode_tick,schedule_tail,bs_main",
    "boot_spine.c": "bsp_vi_mode_index,bsp_lock_init,bsp_lock_take,bsp_lock_give,bsp_game_loop,bsp_pad_read,bsp_resource_request,bsp_vi_tick_start,bsp_lzss,bsp_inflate,bsp_entry,boot_main,idle_thread_entry,main_thread_entry,game_thread_entry,loader_thread_entry,sim_thread_entry",
    "boot_vi.c": "bv_mode_build,bv_time_enable,bv_time_disable,bv_deadline_set,bv_deadline_add",
    "boot_gfx.c": "bg_gfx_init",
    "boot_libultra.c": "bl_si_create_access,bl_si_get_access,bl_si_rel_access,bl_pack_request,bl_pack_read,bl_cont_get_init,osContStartQuery,osContGetQuery,osContStartReadData,osContGetReadData,bl_set_timer_intr,bl_insert_timer,bl_set_timer,bl_timer_interrupt",
    "boot_frontend.c": "fe_startup_screen,fe_startup_text,fe_pak_check_screen,fe_pak_check_text,fe_after_title,fe_after_title_text,fe_menu_row_enabled,fe_menu_sequence,menu_sounds_off,menu_next_enabled,fe_main_menu",
    "boot_menu.c": "bind_text,fe_menu_enter,fe_marker_follow,fe_menu_update,shadow_set,menu_pos,row_label,fe_menu_draw_3d,fe_menu_screen",
    "boot_players.c": "player_modes,fe_players_pads,fe_players_rows,fe_players_enter,bind_text,fe_players_entry,fe_players_car_taken,other_in,walk_from,walk_list,row_accept,cursor_step,fe_players_choose,fe_slot_release,fe_slots_release,fe_players_leave,fe_players_setup,fe_players_screen",
    "boot_mode.c": "bind_text,fe_mode_enabled,fe_mode_setup,fe_mode_animate,mode_exit,fe_mode_screen",
    "audio_adapters.c": "audio_ai_set_next_buffer",
    "boot_inflate.c": "next_word,need_bits,inflater_init,pool_alloc,huft_build,inflate_codes,inflate_stored,inflate_fixed,inflate_dynamic,inflate_block,inflate_loop,boot_inflate_ram",
}
# sources outside game/boot (batch 13): the production hand port at a boot-oracle address;
# test/oracle_boot.c #includes it unless BOOT_ORACLE_NO_AUDIO is defined (set below while it is mutated)
PATHS = {"audio_adapters.c": os.path.join(GC, "boot", "test", "audio_adapters.c")}


def path(f):
    f = os.path.basename(f)
    return PATHS.get(f, os.path.join(BOOT, f))


def defs(src):
    """-D flags for the other units while src is mutated"""
    return ["-DBOOT_ORACLE_NO_AUDIO"] if os.path.basename(src) == "audio_adapters.c" else []
OPS = [
    (r"(?<![<>=!])==(?!=)", "!="), (r"!=", "=="), (r"(?<![<>])<(?![<=])", "<="), (r"<=", "<"),
    (r"(?<![<>-])>(?![>=])", ">="), (r">=", ">"), (r"&&", "||"), (r"\|\|", "&&"),
    (r"(?<=[\w)\]] )\+ (?=[\w(])", "- "), (r"(?<=[\w)\]] )- (?=[\w(])", "+ "),
    (r"(?<=[\w)\]] )\* (?=[\w(])", "+ "),
    (r"\b0x([0-9A-Fa-f]+)u?\b", None),        # constant +1
    (r"\b([1-9][0-9]*)(?![.\w])", None),       # decimal +1
    (r"\b10\.0f\b", "9.0f"),
]
CFLAGS = "-O2 -std=gnu11 -ffp-contract=off -fwrapv -fno-strict-aliasing -w".split()


def incs():
    return ["-I" + GC + "/runtime", "-I" + GC + "/core", "-I" + GC, "-I" + BOOT, "-I" + HERE]


def others(src):
    """the other units of the oracle program, as game/boot/test.sh links them: the spine through test/oracle_spine.c (the statics of boot_spine.c
    reachable), the installers and the Controller Pak libultra the registry names, the host stubs, the two production libraries"""
    rt = GC + "/runtime/"
    lb = os.environ.get("GC_BUILD_DIR", "/tmp/boot-build6-game")
    hand = [os.path.join(BOOT, f) for f in FUNCS if f not in PATHS and f != "boot_spine.c"]
    hand += [os.path.join(BOOT, f) for f in ("boot_adapters.c", "boot_pfs.c", "boot_pfs_rom.c")]
    hand = [h for h in hand if os.path.abspath(h) != os.path.abspath(src)]
    spine = [] if os.path.basename(src) == "boot_spine.c" else [HERE + "/oracle_spine.c"]   # the mutated spine is built as its own oracle_spine unit (build)
    return [HERE + "/oracle_boot.c", HERE + "/oracle_stubs.c", HERE + "/host_stubs.c", rt + "pp_registry.c", rt + "test/pp_fallback_rom.c", rt + "test/mipsi.c",
            GC + "/core/core.c", GC + "/core/test/rdram_mirror.c", GC + "/core/pi_map.c", GC + "/math/sign_extend_call.c"] + spine + hand + \
           [lb + "/ported/libgamecore_ported.a", lb + "/lib/libgamecore.a", GC + "/physics/pa_flag_reset.c", GC + "/physics/pa_input_smooth.c",
            GC + "/physics/pa_pre_sub.c"]


def mutants(lines):
    body = False
    for i, l in enumerate(lines):
        s = l.strip()
        if re.match(r"^(static |void |s32 |u32 |f32 |int )", l) and "(" in l and not s.endswith(";"):
            body = True
        if not body or s.startswith(("#", "/*", "*", "//")) or not s:
            continue
        # shadow-stack layout lines (PP_FRAME size, local out-slot offsets)
        # carry the marker /* frame */: the slots live in the scratch area,
        # which is not game memory, so moving them is not a behaviour
        # change. Such lines get no mutants.
        # shadow-stack mirroring (stores to the ROM frame slots, fp + N) and the
        # pp_call plumbing (the PPArg count after the label string) are not
        # game behaviour: no mutants there (as the race lane's /* frame */ lines)
        if "/* frame */" in l or "PP_FRAME" in l or re.match(r"^\s*pp_st_\w+\(fp \+", l):
            continue
        code = l.split("/*")[0].split("//")[0]
        for pat, rep in OPS:
            for m in re.finditer(pat, code):
                if rep is None and re.search(r'",\s*$', code[:m.start()]):
                    continue
                if rep is None:
                    g = m.group(1)
                    if pat.startswith(r"\b0x"):
                        new = "0x%X%s" % (int(g, 16) + 1, "u" if m.group(0).endswith("u") else "")
                    else:
                        new = str(int(g) + 1)
                else:
                    new = rep
                nl = code[:m.start()] + new + code[m.end():] + l[len(code):]
                if nl != l:
                    yield i, nl, "%s -> %s" % (m.group(0), new)
        if re.match(r"^\s*(pp_(st|call)_\w+|gc_w\w*)\(.*\);\s*$", code):
            yield i, re.sub(r"\S.*", "/* deleted */;", l, count=1), "delete statement"


def ranges(lines, funcs):
    """line index ranges [start, end) of each named top-level function body"""
    out = []
    for f in funcs:
        # the definition, not a forward declaration (batch 13, : the prototypes of
        # boot_sched.c lines 40-44 used to make 5 scheduler bodies unmutated)
        st = next(i for i, l in enumerate(lines) if re.match(r"^\w[\w\s\*]*\b%s\(" % re.escape(f), l)
                  and not l.rstrip().endswith(";"))
        # a one-line definition `void f(void) { ...; }` ends on its own line (batch 13, : the
        # next `}` line used to give bv_time_enable the bodies of bv_time_disable and bv_deadline_set)
        code0 = re.sub(r"/\*.*?\*/|//.*", "", lines[st]).rstrip()
        if code0.endswith("}") and code0.count("{") == code0.count("}") > 0:
            en = st + 1
        else:
            en = next(i for i in range(st + 1, len(lines)) if lines[i].startswith("}")) + 1
        out.append((st, en))
    return out


def build(src_text, srcname, tag, scratch):
    d = os.path.join(scratch, "mut", tag)
    os.makedirs(d, exist_ok=True)
    c = os.path.join(d, os.path.basename(srcname))
    open(c, "w").write(src_text)
    if os.path.basename(srcname) == "boot_spine.c":
        # test/oracle_spine.c includes the file it exposes: the mutant is compiled as that unit over the mutated copy
        wrapper = os.path.join(d, "oracle_spine.c")
        open(wrapper, "w").write(open(os.path.join(HERE, "oracle_spine.c")).read().replace('#include "../boot_spine.c"', '#include "%s"' % c))
        c = wrapper
    o = os.path.join(d, "m.o")
    r = subprocess.run(["cc", "-c"] + CFLAGS + incs() + [c, "-o", o], capture_output=True)
    if r.returncode:
        return None, None
    h = hashlib.sha1(open(o, "rb").read()).hexdigest()
    exe = os.path.join(d, "oracle")
    return o, (h, exe, c)


def run_file(src, cases, mx, jobs, scratch, funcs=None, targets=None):
    lines = open(src).read().split("\n")
    targets = targets or TARGETS[os.path.basename(src)]
    tag = (targets + "_") if funcs else ""
    _, (h0, _, _) = build("\n".join(lines), src, "orig_" + tag + os.path.basename(src), scratch)
    ms = list(mutants(lines))
    rs = ranges(lines, (funcs or FUNCS[os.path.basename(src)]).split(","))
    ms = [m for m in ms if any(s0 <= m[0] < e0 for s0, e0 in rs)][:mx]

    def one(k):
        i, nl, what = ms[k]
        t = list(lines); t[i] = nl
        o, info = build("\n".join(t), src, "%s%s_m%d" % (tag, os.path.basename(src), k), scratch)
        if o is None:
            return k, "uncompilable", what
        h, exe, c = info
        if h == h0:
            return k, "equivalent", what
        r = subprocess.run(["cc", "-O2", "-o", exe, o] + CFLAGS[1:] + incs() + defs(src) + others(src) + ["-lz", "-lm", "-lpthread"], capture_output=True)
        if r.returncode:
            return k, "uncompilable", what
        try:
            r = subprocess.run([exe, cases, "-x", "-f", targets], capture_output=True, timeout=600)
            return k, "killed" if r.returncode else "survived", what
        except subprocess.TimeoutExpired:
            return k, "killed", what

    res = {}
    with cf.ThreadPoolExecutor(jobs) as ex:
        for k, v, what in ex.map(one, range(len(ms))):
            res[k] = v
            if v == "survived":
                print("SURVIVED %s line %d: %s   | %s" % (os.path.basename(src), ms[k][0] + 1, what, lines[ms[k][0]].strip()))
    killed = sum(v == "killed" for v in res.values())
    surv = sum(v == "survived" for v in res.values())
    eq = sum(v == "equivalent" for v in res.values())
    unc = sum(v == "uncompilable" for v in res.values())
    tot = killed + surv
    print("MUTATION %s%s: %d/%d killed = %.1f%% (%d equivalent, %d uncompilable, not counted)" %
          (os.path.basename(src), (" [%s: %s]" % (targets, funcs)) if funcs else "", killed, tot, 100.0 * killed / tot if tot else 100.0, eq, unc), flush=True)
    return tot == 0 or killed / tot >= 0.8


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("oracle", nargs="?"); ap.add_argument("cases", nargs="?", default=os.path.join(HERE, "cases_boot.txt"))
    ap.add_argument("--file"); ap.add_argument("--max", type=int, default=3000)
    ap.add_argument("--jobs", type=int, default=min(os.cpu_count() or 4, int(os.environ.get("GC_MAX_JOBS", "4"))))
    ap.add_argument("--funcs", help="per-function run: bodies to mutate (needs --file, --targets)")
    ap.add_argument("--targets", help="per-function run: oracle targets to run")
    a = ap.parse_args()
    scratch = os.environ.get("GC_BUILD_DIR", "/tmp/boot-build6-game") + "/boot-test"
    files = [path(a.file)] if a.file else [path(f) for f in FUNCS]
    ok = True
    for f in files:
        cases = a.cases
        if os.path.basename(f) == "boot_inflate.c" and not a.file:
            # the DEFLATE decoder's cases are generated at test time (gen_cases_inflate.py, references/audio-musyx.md): test.sh exports them
            cases = os.environ.get("BOOT_INFLATE_CASES")
            if not cases:
                print("SKIP boot_inflate.c: BOOT_INFLATE_CASES not set (game/boot/test.sh generates them)")
                continue
        ok = run_file(f, cases, a.max, a.jobs, scratch, a.funcs, a.targets) and ok
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
