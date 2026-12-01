import time, random, bisect, json
from array import array
U, M, PER = 20000, 250, 400
N = M * PER
def gen():
    R = random.Random(7); ms = array('i'); us = array('i'); rs = bytearray()
    steps = [3, 7, 9, 11, 13, 17, 19, 21, 23, 27]
    for m in range(M):
        s = R.randrange(U); sp = R.choice(steps)
        for j in range(PER):
            ms.append(m); us.append((s + j * sp) % U); rs.append(1 + R.randrange(5))
    order = list(range(N)); R.shuffle(order)
    return ms, us, rs, order
class Csr:
    nL, nI = 20000, 300
    def __init__(s, d):
        ms, us, rs, order = d; s.off = [m * PER for m in range(M + 1)]; s.us = array('i'); s.rs = bytearray()
        for m in range(M):
            idx = sorted(range(m * PER, (m + 1) * PER), key=us.__getitem__)
            s.us.extend(us[i] for i in idx); s.rs.extend(rs[i] for i in idx)
    def trav(s):
        t = 0
        for v in s.rs: t += v
        return t
    def look(s, m, u):
        hi = s.off[m + 1]; p = bisect.bisect_left(s.us, u, s.off[m], hi)
        return s.rs[p] if p < hi and s.us[p] == u else -1
    def ins(s, m, u, r):
        p = bisect.bisect_left(s.us, u, s.off[m], s.off[m + 1]); s.us.insert(p, u); s.rs.insert(p, r)
        off = s.off
        for k in range(m + 1, M + 1): off[k] += 1
class VecVec:
    nL, nI = 2000, 20000
    def __init__(s, d):
        ms, us, rs, order = d; s.us = [[] for _ in range(M)]; s.rs = [[] for _ in range(M)]
        for j in order: s.us[ms[j]].append(us[j]); s.rs[ms[j]].append(rs[j])
    def trav(s):
        t = 0
        for a in s.rs:
            for v in a: t += v
        return t
    def look(s, m, u):
        a = s.us[m]
        for i in range(len(a)):
            if a[i] == u: return s.rs[m][i]
        return -1
    def ins(s, m, u, r): s.us[m].append(u); s.rs[m].append(r)
class Static:
    nL, nI = 10, 20
    def __init__(s, d):
        ms, us, rs, order = d; s.ms = array('i', (ms[j] for j in order)); s.us = array('i', (us[j] for j in order)); s.rs = bytearray(rs[j] for j in order)
    def trav(s):
        t = 0
        for v in s.rs: t += v
        return t
    def look(s, m, u):
        ms, us = s.ms, s.us
        for i in range(len(ms)):
            if ms[i] == m and us[i] == u: return s.rs[i]
        return -1
    def ins(s, m, u, r):
        a = array('i', s.ms); b = array('i', s.us); c = bytearray(s.rs); a.append(m); b.append(u); c.append(r); s.ms, s.us, s.rs = a, b, c
class Flat:
    nL, nI = 10, 20000
    def __init__(s, d):
        ms, us, rs, order = d; s.ms = []; s.us = []; s.rs = []
        for j in order: s.ins(ms[j], us[j], rs[j])
    def trav(s):
        t = 0
        for v in s.rs: t += v
        return t
    def look(s, m, u):
        ms, us = s.ms, s.us
        for i in range(len(ms)):
            if ms[i] == m and us[i] == u: return s.rs[i]
        return -1
    def ins(s, m, u, r): s.ms.append(m); s.us.append(u); s.rs.append(r)
class MyList:
    nL, nI = 2000, 20000
    def __init__(s, d):
        ms, us, rs, order = d; s.head = [None] * M
        for j in order: s.ins(ms[j], us[j], rs[j])
    def trav(s):
        t = 0
        for p in s.head:
            while p is not None: t += p[1]; p = p[2]
        return t
    def look(s, m, u):
        p = s.head[m]
        while p is not None:
            if p[0] == u: return p[1]
            p = p[2]
        return -1
    def ins(s, m, u, r): s.head[m] = [u, r, s.head[m]]
class UMap:
    nL, nI = 20000, 20000
    def __init__(s, d):
        ms, us, rs, order = d; s.d = {}
        for j in order: s.d[ms[j] * U + us[j]] = rs[j]
    def trav(s):
        t = 0
        for v in s.d.values(): t += v
        return t
    def look(s, m, u): return s.d.get(m * U + u, -1)
    def ins(s, m, u, r): s.d[m * U + u] = r
class Avl:
    nL, nI = 20000, 5000
    def __init__(s, d):
        ms, us, rs, order = d; s.root = None
        for j in order: s.root = s.put(s.root, ms[j] * U + us[j], rs[j])
    @staticmethod
    def put(x, k, v):
        if x is None: return [k, v, None, None, 1]
        put = Avl.put
        if k < x[0]: x[2] = put(x[2], k, v)
        elif k > x[0]: x[3] = put(x[3], k, v)
        else: x[1] = v; return x
        l, r = x[2], x[3]; hl = l[4] if l else 0; hr = r[4] if r else 0
        x[4] = (hl if hl > hr else hr) + 1; b = hl - hr
        if b > 1:
            if (l[2][4] if l[2] else 0) < (l[3][4] if l[3] else 0): x[2] = Avl.rl(l)
            return Avl.rr(x)
        if b < -1:
            if (r[3][4] if r[3] else 0) < (r[2][4] if r[2] else 0): x[3] = Avl.rr(r)
            return Avl.rl(x)
        return x
    @staticmethod
    def up(x):
        l, r = x[2], x[3]; hl = l[4] if l else 0; hr = r[4] if r else 0; x[4] = (hl if hl > hr else hr) + 1
    @staticmethod
    def rr(y):
        x = y[2]; y[2] = x[3]; x[3] = y; Avl.up(y); Avl.up(x); return x
    @staticmethod
    def rl(x):
        y = x[3]; x[3] = y[2]; y[2] = x; Avl.up(x); Avl.up(y); return y
    def trav(s):
        t = 0; stk = []; x = s.root
        while x is not None or stk:
            while x is not None: stk.append(x); x = x[2]
            x = stk.pop(); t += x[1]; x = x[3]
        return t
    def look(s, m, u):
        k = m * U + u; x = s.root
        while x is not None:
            if k < x[0]: x = x[2]
            elif k > x[0]: x = x[3]
            else: return x[1]
        return -1
    def ins(s, m, u, r): s.root = Avl.put(s.root, m * U + u, r)
class Dense:
    nL, nI = 20000, 20000
    def __init__(s, d):
        ms, us, rs, order = d; s.g = bytearray(U * M)
        for i in range(N): s.g[ms[i] * U + us[i]] = rs[i]
    def trav(s):
        t = 0
        for v in s.g:
            if v: t += v
        return t
    def look(s, m, u):
        v = s.g[m * U + u]; return v if v else -1
    def ins(s, m, u, r): s.g[m * U + u] = r
KINDS = {'csr': Csr, 'vecvec': VecVec, 'static': Static, 'flat': Flat, 'mylist': MyList, 'umap': UMap, 'stdmap': Avl, 'dense': Dense}
DATA = None
def run(key):
    global DATA
    if DATA is None: DATA = gen()
    ms, us, rs, order = DATA; s = KINDS[key](DATA); R = random.Random(99); pc = time.perf_counter
    rep = 1 if key == 'dense' else 3
    t0 = pc()
    for _ in range(rep): tot = s.trav()
    trav = (pc() - t0) * 1e9 / rep / N
    q = [R.randrange(N) for _ in range(s.nL)]; hit = 0; look = s.look
    t0 = pc()
    for j in q:
        if look(ms[j], us[j]) > 0: hit += 1
    lk = (pc() - t0) * 1e9 / s.nL
    args = [(R.randrange(M), R.randrange(U), 1 + i % 5) for i in range(s.nI)]; ins = s.ins
    t0 = pc()
    for m, u, r in args: ins(m, u, r)
    it = (pc() - t0) * 1e9 / s.nI
    return json.dumps({'trav': trav, 'look': lk, 'ins': it, 'sum': tot, 'ok': hit == s.nL})
