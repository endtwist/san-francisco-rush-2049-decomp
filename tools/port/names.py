"""tools/port/names.py — evidence names of registry entries (tools/port/data/names.tsv).

The decomp's symbol names are evidence for function boundaries only; names.tsv
renames a registry entry to what the ROM code does. Shared by gen_all.py (emit a
wave-1 port under its evidence name) and rename.py (one-shot migration of every
derived file).

  load(part=None) -> [(part, addr, symbol, name, evidence)]
  canon(text, symbol, name) -> the port source with the function's own
      identifiers renamed: the registry name string, pp_<s>, pp_info_<s>,
      pp_thunk_<s>, the bare symbol in comments/labels and port paths
      gen/<sub>/<s>.c / overrides/<s>.c. Decomp references are kept: a token
      preceded by '/', ':' or '.' (decomp source paths, `file.c:symbol`
      candidates, linkaddr `fn.var`) is not renamed.
"""
import os, re

HERE = os.path.dirname(os.path.abspath(__file__))
NAMES = os.path.join(HERE, 'data', 'names.tsv')


def load(part=None):
    out = []
    if not os.path.exists(NAMES):
        return out
    for line in open(NAMES):
        if not line.strip() or line.startswith('#'):
            continue
        body, _, ev = line.rstrip('\n').partition('#')
        t = body.split()
        if len(t) < 4:
            continue
        p, a, s, n = t[:4]
        if part is None or p == part:
            out.append((p, int(a, 16), s, n, ev.strip()))
    return out


def token_re(symbol):
    return re.compile(r'(?<![/:.\w])((?:pp_(?:info_|thunk_)?)?)' + re.escape(symbol) + r'(?!\w)')


def path_re(symbol):
    return re.compile(r'((?:^|[\s"\'(=])(?:\S*/)?(?:gen|overrides)/(?:\w+/)?)' + re.escape(symbol) + r'\.c\b', re.M)


def canon(text, symbol, name):
    """rename one function's identifiers in text (see module doc); lines that
    name a decomp SOURCE (header ` *   source ...`) are kept verbatim"""
    tr, pr = token_re(symbol), path_re(symbol)
    out = []
    for line in text.split('\n'):
        if re.match(r'\s*\*\s+source\s*:', line):
            out.append(line)
            continue
        line = pr.sub(lambda m: m.group(1) + name + '.c', line)
        out.append(tr.sub(lambda m: m.group(1) + name, line))
    return '\n'.join(out)
