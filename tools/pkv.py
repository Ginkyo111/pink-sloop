#!/usr/bin/env python3
"""pkv.py source.pk out.bin [-v]: the little language of the games and visualisers (jeux/README.md) into the program
that firmware/src/vis_vm.c runs. Written for Pink Sloop; GPL-3.0-only."""
import os, re, struct, sys
SYS = {n: (i, a & 15, a >> 4) for i, (n, a) in enumerate([
    ('cls', 1), ('rect', 5), ('line', 5), ('disc', 4), ('pget', 18), ('quad', 9), ('text', 5), ('num', 5), ('sprite', 5),
    ('fade', 1), ('grow', 1), ('glow', 5), ('grad', 7), ('sin', 17), ('rnd', 17), ('sqrt', 17), ('in', 17), ('pal', 2), ('scratch', 1), ('zoom', 3)])}
INS = dict(dt=0, beat=1, playing=2, kick=3, snare=4, hit=5, keys=6, bpm=7)          # a word of its own
INA = dict(knob=8, lvl=12, flash=20, bar=32, wave=64)                               # name[i]
BIN = {'+': 0xA0, '-': 0xA1, '*': 0xA2, '/': 0xA3, '%': 0xA4, '&': 0xA5, '|': 0xA6, '^': 0xA7, '<<': 0xA8, '>>': 0xA9,
       '==': 0xAA, '!=': 0xAB, '<': 0xAC, '<=': 0xAD, 'min': 0xAE, 'max': 0xAF, 'mul': 0xB0}
PREC = [['||'], ['&&'], ['|'], ['^'], ['&'], ['==', '!='], ['<', '<=', '>', '>='], ['<<', '>>'], ['+', '-'], ['*', '/', '%']]
TOK = re.compile(r'\s+|//[^\n]*|/\*.*?\*/|(?P<s>"[^"]*")|(?P<h>#[0-9a-fA-F]{6})|(?P<n>0x[0-9a-fA-F]+|\d+)|(?P<w>[A-Za-z_]\w*)|'
                 r'(?P<o><<=|>>=|\+\+|--|&&|\|\||[-+*/%&|^]=|<<|>>|[<>=!]=|[-+*/%&|^<>=!?:;,(){}\[\]~])', re.S)


def w32(v): return (v + 2**31) % 2**32 - 2**31


def ev(o, a, b):
    q = lambda: abs(a) // abs(b) * (1 if (a < 0) == (b < 0) else -1) if b else 0
    return w32({'+': lambda: a + b, '-': lambda: a - b, '*': lambda: a * b, '/': q, '%': lambda: a - q() * b if b else 0, '&': lambda: a & b,
                '|': lambda: a | b, '^': lambda: a ^ b, '<<': lambda: a << (b & 31), '>>': lambda: a >> (b & 31), '==': lambda: int(a == b),
                '!=': lambda: int(a != b), '<': lambda: int(a < b), '<=': lambda: int(a <= b), 'min': lambda: min(a, b),
                'max': lambda: max(a, b), 'mul': lambda: w32(a * b) >> 8}[o]())


def share(o):
    """what comes back, the same steps with no jump into nor out of them, is written once and called: smaller, a little slower"""
    o = list(o); size = lambda x: 0 if x[0] == 'l' else 3 if x[0] == 'j' else len(x); n = 0; tail = []
    free = lambda x: isinstance(x, bytes) and x != b'\x87' or x[0] == 'j' and x[1] == 0x86
    while True:
        runs = []; i = 0
        while i < len(o):
            j = i
            while j < len(o) and free(o[j]): j += 1
            if j - i > 1: runs.append((i, j))
            i = max(j, i + 1)
        at = {}
        for i, j in runs:
            for p in range(i, j):
                for q in range(p + 2, min(j, p + 40) + 1): at.setdefault(tuple(o[p:q]), []).append(p)
        best = (2, None, None)
        for k, P in at.items():
            if len(P) < 2: continue
            w = sum(map(size, k)); U = []
            for p in P:
                if not U or p >= U[-1] + len(k): U.append(p)
            g = len(U) * w - len(U) * 3 - w - 1
            if g > best[0]: best = (g, k, U)
        if not best[1]: return o
        g, k, U = best; n += 1; name = f'part {n}'
        for p in reversed(U): o[p:p + len(k)] = [('j', 0x86, name)]
        o += [('l', name), *k, b'\x87']


class Pkv:
    def __init__(s, src, base='.'):
        while re.search(r'^use "', src, re.M):
            src = re.sub(r'^use "(\w+)(?::([^"]*))?";', lambda m: open(f'{base}/{m[1]}.pk', encoding='utf-8').read().replace('$1', m[2] or ''), src, flags=re.M)      # use "file:words": the words where it says $1
        s.t = []; p = 0
        while p < len(src):
            m = TOK.match(src, p)
            if not m: raise SyntaxError(f'line {src.count(chr(10), 0, p) + 1}: {src[p:p+20]!r}')
            if m.lastgroup: s.t.append((m.lastgroup, m[m.lastgroup], src.count('\n', 0, p) + 1))
            p = m.end()
        s.t.append(('e', '', 0)); s.p = 0
        s.name = '?'; s.pal = [0xFFFF] * 16; s.const = {}; s.data = bytearray(); s.daddr = {'PAL': (-32, 'words'), 'MEM': (-56, 'bytes')};      # PAL[i]: the module's own palette, 565; MEM[i]: a byte of it, and of the flash after it
        s.strs = {}
        s.arr = {}; s.glob = {}; s.vars = []; s.fn = {}; s.use = {}
        while s.t[s.p][0] != 'e': s.top()

    def err(s, m): raise SyntaxError(f'line {s.t[s.p][2]}: {m}, at {s.t[s.p][1]!r}')
    def at(s, v): return s.t[s.p][1] == v and s.t[s.p][0] in 'ow'
    def ok(s, v):
        if s.at(v): s.p += 1; return True
        return False
    def need(s, v):
        if not s.ok(v): s.err(f'{v!r} expected')
    def word(s):
        k, v, _ = s.t[s.p]
        if k != 'w': s.err('a name expected')
        s.p += 1; return v
    def cst(s):
        e = s.ex()
        if e[0] != 'n': s.err('a constant expected')
        return e[1]

    def top(s):
        w = s.word()
        if w == 'name': s.name = s.t[s.p][1][1:-1]; s.p += 1; s.need(';')
        elif w == 'palette':
            for i in range(16):
                if s.t[s.p][0] != 'h': break
                c = int(s.t[s.p][1][1:], 16); s.pal[i] = (c >> 19) << 11 | (c >> 10 & 63) << 5 | (c >> 3 & 31); s.p += 1
            s.need(';')
        elif w == 'const':
            while True:
                n = s.word(); s.need('='); s.const[n] = s.cst()
                if not s.ok(','): break
            s.need(';')
        elif w in ('bytes', 'words'):
            n = s.word(); s.need('='); L = []
            while True:
                if s.t[s.p][0] == 's': L += [ord(c) for c in s.t[s.p][1][1:-1]] + [0]; s.p += 1
                else: L.append(s.cst())
                if not s.ok(','): break
            s.need(';'); s.daddr[n] = (len(s.data), w)
            s.data += bytes(v & 255 for v in L) if w == 'bytes' else b''.join(struct.pack('<H', v & 0xFFFF) for v in L)
        elif w == 'picture':
            n = s.word(); R = []
            while s.t[s.p][0] == 's': R.append(s.t[s.p][1][1:-1]); s.p += 1
            s.need(';'); W = max(map(len, R)); s.daddr[n] = (len(s.data), 'bytes'); s.const[n + '_w'] = W; s.const[n + '_h'] = len(R)
            s.data += bytes([W, len(R)])
            for r in R:
                r = [int(c) if c in '123' else 0 for c in r.ljust(W)] + [0] * 3
                s.data += bytes(r[x] | r[x + 1] << 2 | r[x + 2] << 4 | r[x + 3] << 6 for x in range(0, (W + 3) // 4 * 4, 4))
        elif w in ('var', 'int', 'byte'): s.decl(w, s.glob, '')
        elif w == 'fn':
            n = s.word(); s.need('('); loc = {}; ps = []
            while not s.ok(')'):
                a = s.word(); loc[a] = f'{n}.{a}'; s.vars.append(loc[a]); ps.append(loc[a]); s.ok(',')
            s.fn[n] = [ps, None, False]; s.loc = loc; s.cur = n; s.fn[n][1] = s.block()
        else: s.p -= 1; s.err('unknown declaration')

    def decl(s, w, scope, pre):
        out = []
        while True:
            n = s.word()
            if s.ok('['):
                if pre: s.err('arrays are declared outside functions')
                k = s.cst(); s.need(']'); s.arr[n] = (w, k)
            else:
                scope[n] = pre + n
                if pre + n not in s.vars: s.vars.append(pre + n)
                if s.ok('='):
                    e = s.ex()
                    if not pre: s.err('a value is given in start()')
                    out.append(('=', ('v', pre + n), e))
            if not s.ok(','): break
        s.need(';'); return ('{', out)

    def block(s):
        s.need('{'); L = []
        while not s.ok('}'): L.append(s.st())
        return ('{', L)

    def st(s):
        if s.at('{'): return s.block()
        if s.ok(';'): return ('{', [])
        if s.ok('var'): return s.decl('var', s.loc, s.cur + '.')
        if s.ok('if'):
            s.need('('); c = s.ex(); s.need(')'); a = s.st(); b = s.st() if s.ok('else') else None
            return ('if', c, a, b)
        if s.ok('while'):
            s.need('('); c = s.ex(); s.need(')'); return ('for', None, c, None, s.st())
        if s.ok('for'):
            s.need('('); i = None
            if s.ok('var'): i = s.decl('var', s.loc, s.cur + '.')
            elif not s.ok(';'): i = s.simple(); s.need(';')
            c = None if s.at(';') else s.ex(); s.need(';'); e = None if s.at(')') else s.simple(); s.need(')')
            return ('for', i, c, e, s.st())
        if s.ok('break'): s.need(';'); return ('break',)
        if s.ok('continue'): s.need(';'); return ('continue',)
        if s.ok('return'):
            e = None if s.at(';') else s.ex(); s.need(';')
            if e: s.fn[s.cur][2] = True
            return ('return', e)
        r = s.simple(); s.need(';'); return r

    def simple(s):
        L = [s.one()]
        while s.ok(','): L.append(s.one())
        return L[0] if len(L) == 1 else ('{', L)

    def one(s):
        l = s.un()
        for o in ('++', '--'):
            if s.ok(o): return s.asg(l, ('b', '+', l, ('n', 1 if o == '++' else -1)))
        if s.ok('='): return s.asg(l, s.ex())
        for o in ('<<', '>>', '+', '-', '*', '/', '%', '&', '|', '^'):
            if s.ok(o + '='): return s.asg(l, s.bin(o, l, s.ex()))
        if l[0] != 'c': s.err('a statement expected')
        return ('x', l)

    def asg(s, l, e):
        if l[0] not in ('v', 'a'): s.err('cannot be set')
        return ('=', l, e)

    def bin(s, o, a, b):
        if o == '>': return s.bin('<', b, a)
        if o == '>=': return s.bin('<=', b, a)
        if a[0] == 'n' and b[0] == 'n' and o in BIN: return ('n', ev(o, a[1], b[1]))
        if o in '+*' and a[0] == 'n': a, b = b, a
        if o == '-' and b[0] == 'n': o, b = '+', ('n', -b[1])
        if b[0] == 'n':
            if o == '+' and b[1] == 0 or o in '*/' and b[1] == 1: return a
            if o == '+' and a[0] == 'b' and a[1] == '+' and a[3][0] == 'n': return s.bin('+', a[2], ('n', a[3][1] + b[1]))
        return ('b', o, a, b)

    def ex(s, l=0):
        if l == 0:
            c = s.ex(1)
            if s.ok('?'): a = s.ex(); s.need(':'); return ('?', c, a, s.ex())
            return c
        if l > len(PREC): return s.un()
        a = s.ex(l + 1)
        while s.t[s.p][0] == 'o' and s.t[s.p][1] in PREC[l - 1]: o = s.t[s.p][1]; s.p += 1; a = s.bin(o, a, s.ex(l + 1))
        return a

    def un(s):
        if s.ok('-'): e = s.un(); return ('n', w32(-e[1])) if e[0] == 'n' else ('u', '-', e)
        if s.ok('~'): return s.bin('^', s.un(), ('n', -1))
        if s.ok('!'): e = s.un(); return ('n', int(not e[1])) if e[0] == 'n' else ('u', '!', e)
        if s.ok('('): e = s.ex(); s.need(')'); return e
        k, v, _ = s.t[s.p]
        if k == 'n': s.p += 1; return ('n', int(v, 0))
        if k == 's':
            s.p += 1
            if v not in s.strs: s.strs[v] = len(s.data); s.data += v[1:-1].encode('ascii') + b'\0'
            return ('n', 56 + s.strs[v])
        v = s.word()
        if s.ok('('):
            A = []
            while not s.ok(')'): A.append(s.ex()); s.ok(',')
            if v in ('min', 'max', 'mul'): return s.bin(v, *A)
            if v == 'cos': return ('c', 'sin', [s.bin('+', A[0], ('n', 256))])
            if v == 'abs': return ('abs', A[0])
            return ('c', v, A)
        if s.ok('['):
            i = s.ex(); s.need(']')
            if v in INA: return ('c', 'in', [s.bin('+', i, ('n', INA[v]))])
            if v in s.daddr:
                a, w = s.daddr[v]
                return ('d', w, s.bin('+', i, ('n', 56 + a)) if w == 'bytes' else s.bin('+', s.bin('*', i, ('n', 2)), ('n', 56 + a)))
            if v not in s.arr: s.err(f'no array {v}')
            return ('a', v, i)
        if v in s.loc if hasattr(s, 'loc') else False: return ('v', s.loc[v])
        if v in s.const: return ('n', s.const[v])
        if v in s.daddr: return ('n', 56 + s.daddr[v][0])
        if v in INS: return ('c', 'in', [('n', INS[v])])
        if v in s.glob: return ('v', s.glob[v])
        s.err(f'{v} is unknown')

    # ---- the program ----
    def e(s, x):
        k = x[0]
        if k == 'n':
            v = x[1]
            if -256 < v < 0: s.e(('n', -v)); s.o.append(b'\x8e'); return
            s.o.append(bytes([0x60 + v]) if 0 <= v < 32 else bytes([0x82, v]) if 0 <= v < 256 else b'\x83' + struct.pack('<h', v) if -32768 <= v < 32768 else None)
            if s.o[-1] is None:
                s.o.pop(); s.e(('n', v >> 15)); s.e(('n', 15)); s.o.append(b'\xa8')
                if v & 0x7fff: s.e(('n', v & 0x7fff)); s.o.append(b'\xa6')
        elif k == 'v': s.ld(x[1])
        elif k == 'a':
            w, n = s.arr[x[1]]; i = x[2]
            if w == 'int' and i[0] == 'n' and s.base[x[1]] // 4 + i[1] < 256: return s.ldn(s.base[x[1]] // 4 + i[1])
            s.addr(x); s.o.append(b'\x8b' if w == 'int' else b'\x8a')
        elif k == 'd': s.e(x[2]); s.o.append(b'\x8c' if x[1] == 'bytes' else b'\x8d')
        elif k == 'u': s.e(x[2]); s.o.append(b'\x8e' if x[1] == '-' else b'\x8f')
        elif k == 'abs': s.e(x[1]); s.o += [b'\x89', b'\x8e', b'\xaf']
        elif k == 'b':
            if x[1] in ('&&', '||'):
                f, z = s.lab(), s.lab(); s.br(x, f, False); s.e(('n', 1)); s.o += [('j', 0x84, z), ('l', f)]; s.e(('n', 0)); s.o.append(('l', z))
            elif x[1] == '+' and x[3][0] == 'n' and -256 < x[3][1] < 0: s.e(x[2]); s.e(('n', -x[3][1])); s.o.append(b'\xa1')
            else: s.e(x[2]); s.e(x[3]); s.o.append(bytes([BIN[x[1]]]))
        elif k == '?':
            if x[1][0] == 'n': return s.e(x[2] if x[1][1] else x[3])
            f, z = s.lab(), s.lab(); s.br(x[1], f, False); s.e(x[2]); s.o += [('j', 0x84, z), ('l', f)]; s.e(x[3]); s.o.append(('l', z))
        elif k == 'c':
            if x[1] in s.fn:
                f = s.fn[x[1]]
                if len(f[0]) != len(x[2]): raise SyntaxError(f'{x[1]}: {len(f[0])} arguments')
                for a in x[2]: s.e(a)
                s.o.append(('j', 0x86, 'fn ' + x[1])); s.called.add(x[1])
            elif x[1] in SYS:
                if SYS[x[1]][1] != len(x[2]): raise SyntaxError(f'{x[1]}: {SYS[x[1]][1]} arguments, {len(x[2])} given')
                for a in x[2]: s.e(a)
                s.o.append(bytes([0xC0 + SYS[x[1]][0]]))
            else: raise SyntaxError(f'no function {x[1]}')
        else: raise SyntaxError(k)

    def lab(s): s.nl += 1; return s.nl
    def ld(s, n): s.use[n] = s.use.get(n, 0) + 1; s.ldn(s.slot[n])
    def ldn(s, i): s.o.append(bytes([i]) if i < 64 else bytes([0x80, i]))
    def sto(s, n):
        s.use[n] = s.use.get(n, 0) + 1; i = s.slot[n]; s.stn(i)
    def stn(s, i): s.o.append(bytes([0x40 + i]) if i < 32 else bytes([0x81, i]))
    def addr(s, x):
        w, n = s.arr[x[1]]; b = s.base[x[1]]; s.e(s.bin('+', x[2], ('n', b // 4 if w == 'int' else b)))

    def br(s, c, l, when):                      # to l when c is (when)
        if c[0] == 'u' and c[1] == '!': return s.br(c[2], l, not when)
        if c[0] == 'b' and c[1] in ('&&', '||'):
            if (c[1] == '&&') != when: s.br(c[2], l, when); s.br(c[3], l, when)
            else: z = s.lab(); s.br(c[2], z, not when); s.br(c[3], l, when); s.o.append(('l', z))
            return
        if c[0] == 'n':
            if bool(c[1]) == when: s.o.append(('j', 0x84, l))
            return
        s.e(c)
        if when: s.o.append(b'\x8f')
        s.o.append(('j', 0x85, l))

    def s_(s, x):
        k = x[0]
        if k == '{':
            for y in x[1]: s.s_(y)
        elif k == '=':
            l, e = x[1], x[2]
            if l[0] == 'v':
                if e[0] == 'b' and e[1] == '+' and e[2] == l and e[3][0] == 'n' and -128 <= e[3][1] < 128:
                    s.use[l[1]] = s.use.get(l[1], 0) + 1; s.o.append(bytes([0x90, s.slot[l[1]], e[3][1] & 255]))
                else: s.e(e); s.sto(l[1])
            else:
                w, n = s.arr[l[1]]
                if w == 'int' and l[2][0] == 'n' and s.base[l[1]] // 4 + l[2][1] < 256: s.e(e); s.stn(s.base[l[1]] // 4 + l[2][1])
                else: s.addr(l); s.e(e); s.o.append(b'\xb2' if w == 'int' else b'\xb1')
        elif k == 'x':
            s.e(x[1]); c = x[1][1]
            if s.fn[c][2] if c in s.fn else SYS[c][2]: s.o.append(b'\x88')
        elif k == 'if':
            if x[1][0] == 'n': return s.s_(x[2]) if x[1][1] else s.s_(x[3]) if x[3] else None
            f = s.lab(); s.br(x[1], f, False); s.s_(x[2])
            if x[3]: z = s.lab(); s.o += [('j', 0x84, z), ('l', f)]; s.s_(x[3]); s.o.append(('l', z))
            else: s.o.append(('l', f))
        elif k == 'for':
            t, n, z = s.lab(), s.lab(), s.lab()
            if x[1]: s.s_(x[1])
            s.o.append(('l', t))
            if x[2]: s.br(x[2], z, False)
            s.lp.append((z, n)); s.s_(x[4]); s.lp.pop(); s.o.append(('l', n))
            if x[3]: s.s_(x[3])
            s.o += [('j', 0x84, t), ('l', z)]
        elif k == 'break': s.o.append(('j', 0x84, s.lp[-1][0]))
        elif k == 'continue': s.o.append(('j', 0x84, s.lp[-1][1]))
        elif k == 'return':
            if x[1]: s.e(x[1])
            s.o.append(b'\x87')
        else: raise SyntaxError(k)

    def gen(s, order):
        s.slot = {n: i for i, n in enumerate(order)}; s.use = {}; s.o = []; s.nl = 0; s.lp = []; s.called = {'start', 'draw'}; s.base = {}
        p = len(order) * 4
        for w in ('int', 'byte'):
            for n, (t, k) in s.arr.items():
                if t == w: s.base[n] = p; p += k * (4 if w == 'int' else 1)
        s.mem = p
        done = set()
        while s.called - done:
            for n in [n for n in s.fn if n in s.called and n not in done]:
                done.add(n); ps, body, _ = s.fn[n]; s.o.append(('l', 'fn ' + n))
                for a in reversed(ps): s.sto(a)
                s.s_(body)
                if s.o[-1] != b'\x87': s.o.append(b'\x87')

    def build(s):
        for f in ('start', 'draw'): assert f in s.fn, f'fn {f}() is missing'
        order = list(s.vars)
        for _ in range(3): s.gen(order); order = sorted([v for v in order if v in s.use], key=lambda v: -s.use[v])
        s.gen(order)
        assert len(order) <= 256 and s.mem <= 2048, f'memory: {s.mem} bytes'
        # a call then the return: a jump
        o = s.o
        for i in range(len(o) - 1):
            if o[i][0] == 'j' and o[i][1] == 0x86 and o[i + 1] == b'\x87': o[i] = ('j', 0x84, o[i][2])
        o = s.o = share(o)
        p = 56 + len(s.data); L = {}; q = p
        for x in o:
            if x[0] == 'l': L[x[1]] = q
            else: q += 3 if x[0] == 'j' else len(x)
        code = b''.join(b'' if x[0] == 'l' else struct.pack('<BH', x[1], L[x[2]]) if x[0] == 'j' else x for x in o)
        h = b'PKV1\1\0' + struct.pack('<HH', L['fn start'], L['fn draw']) + s.name.encode('ascii')[:13].ljust(14, b'\0') + struct.pack('<16H', *s.pal)
        return h + s.data + code


if __name__ == '__main__':
    P = Pkv(open(sys.argv[1], encoding='utf-8').read(), os.path.dirname(sys.argv[1]) or '.'); B = P.build()
    open(sys.argv[2], 'wb').write(B)
    print(f'{sys.argv[1].split("/")[-1]:16s} {len(B):5d} B / 3840, memory {P.mem} / 2048, data {len(P.data)}')
    if len(B) > 3840: sys.exit(f'too big by {len(B) - 3840}')
