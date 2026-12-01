// Demo benchmark: the same eight stores, compiled from C++ to WebAssembly.
#include <vector>
#include <unordered_map>
#include <map>
#include <algorithm>
#include <cstdint>
#include <cstring>
extern "C" __attribute__((import_module("env"), import_name("now"))) double now_ms();
static const uint32_t U = 20000, M = 250, PER = 400, N = M * PER;
struct Rng { uint64_t s; uint32_t next() { s = s * 6364136223846793005ULL + 1442695040888963407ULL; return (uint32_t)(s >> 33); } uint32_t below(uint32_t n) { return next() % n; } };
struct Data { std::vector<uint32_t> ms, us; std::vector<uint8_t> rs; std::vector<uint32_t> ord; };
static Data* D = nullptr;
static void gen() {
    D = new Data(); Rng R{7}; static const uint32_t steps[10] = {3, 7, 9, 11, 13, 17, 19, 21, 23, 27};
    for (uint32_t m = 0; m < M; ++m) { uint32_t s = R.below(U), sp = steps[R.below(10)];
        for (uint32_t j = 0; j < PER; ++j) { D->ms.push_back(m); D->us.push_back((s + j * sp) % U); D->rs.push_back(1 + R.below(5)); } }
    D->ord.resize(N); for (uint32_t i = 0; i < N; ++i) D->ord[i] = i;
    for (uint32_t i = N - 1; i > 0; --i) std::swap(D->ord[i], D->ord[R.below(i + 1)]);
}
struct Csr { std::vector<uint32_t> us, off; std::vector<uint8_t> rs;
    Csr() { off.resize(M + 1); for (uint32_t m = 0; m <= M; ++m) off[m] = m * PER; us.resize(N); rs.resize(N); std::vector<uint32_t> idx(PER);
        for (uint32_t m = 0; m < M; ++m) { for (uint32_t i = 0; i < PER; ++i) idx[i] = m * PER + i; std::sort(idx.begin(), idx.end(), [](uint32_t a, uint32_t b) { return D->us[a] < D->us[b]; });
            for (uint32_t i = 0; i < PER; ++i) { us[off[m] + i] = D->us[idx[i]]; rs[off[m] + i] = D->rs[idx[i]]; } } }
    uint64_t trav() const { uint64_t s = 0; for (uint8_t v : rs) s += v; return s; }
    int look(uint32_t m, uint32_t u) const { auto b = us.begin() + off[m], e = us.begin() + off[m + 1]; auto p = std::lower_bound(b, e, u); return (p != e && *p == u) ? rs[p - us.begin()] : -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { auto p = std::lower_bound(us.begin() + off[m], us.begin() + off[m + 1], u); size_t i = p - us.begin(); us.insert(p, u); rs.insert(rs.begin() + i, r); for (uint32_t k = m + 1; k <= M; ++k) ++off[k]; }
    static const uint32_t nL = 500000, nI = 2000; };
struct VecVec { std::vector<std::vector<uint32_t>> us; std::vector<std::vector<uint8_t>> rs;
    VecVec() : us(M), rs(M) { for (uint32_t j : D->ord) { us[D->ms[j]].push_back(D->us[j]); rs[D->ms[j]].push_back(D->rs[j]); } }
    uint64_t trav() const { uint64_t s = 0; for (auto& a : rs) for (uint8_t v : a) s += v; return s; }
    int look(uint32_t m, uint32_t u) const { auto& a = us[m]; for (size_t i = 0; i < a.size(); ++i) if (a[i] == u) return rs[m][i]; return -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { us[m].push_back(u); rs[m].push_back(r); }
    static const uint32_t nL = 100000, nI = 500000; };
struct Static { uint32_t *ms, *us; uint8_t* rs; uint32_t n;
    Static() : ms(new uint32_t[N]), us(new uint32_t[N]), rs(new uint8_t[N]), n(N) { for (uint32_t i = 0; i < N; ++i) { uint32_t j = D->ord[i]; ms[i] = D->ms[j]; us[i] = D->us[j]; rs[i] = D->rs[j]; } }
    ~Static() { delete[] ms; delete[] us; delete[] rs; }
    uint64_t trav() const { uint64_t s = 0; for (uint32_t i = 0; i < n; ++i) s += rs[i]; return s; }
    int look(uint32_t m, uint32_t u) const { for (uint32_t i = 0; i < n; ++i) if (ms[i] == m && us[i] == u) return rs[i]; return -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { uint32_t *a = new uint32_t[n + 1], *b = new uint32_t[n + 1]; uint8_t* c = new uint8_t[n + 1];
        memcpy(a, ms, n * 4); memcpy(b, us, n * 4); memcpy(c, rs, n); a[n] = m; b[n] = u; c[n] = r; delete[] ms; delete[] us; delete[] rs; ms = a; us = b; rs = c; ++n; }
    static const uint32_t nL = 300, nI = 300; };
struct Flat { std::vector<uint32_t> ms, us; std::vector<uint8_t> rs;
    Flat() { for (uint32_t j : D->ord) ins(D->ms[j], D->us[j], D->rs[j]); }
    uint64_t trav() const { uint64_t s = 0; for (uint8_t v : rs) s += v; return s; }
    int look(uint32_t m, uint32_t u) const { for (size_t i = 0; i < ms.size(); ++i) if (ms[i] == m && us[i] == u) return rs[i]; return -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { ms.push_back(m); us.push_back(u); rs.push_back(r); }
    static const uint32_t nL = 300, nI = 1000000; };
struct MyList { struct Node { uint32_t u; uint8_t r; Node* next; }; std::vector<Node*> head;
    MyList() : head(M, nullptr) { for (uint32_t j : D->ord) ins(D->ms[j], D->us[j], D->rs[j]); }
    ~MyList() { for (Node* p : head) while (p) { Node* q = p->next; delete p; p = q; } }
    uint64_t trav() const { uint64_t s = 0; for (Node* p : head) for (; p; p = p->next) s += p->r; return s; }
    int look(uint32_t m, uint32_t u) const { for (Node* p = head[m]; p; p = p->next) if (p->u == u) return p->r; return -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { head[m] = new Node{u, r, head[m]}; }
    static const uint32_t nL = 100000, nI = 500000; };
struct UMap { std::unordered_map<uint32_t, uint8_t> d;
    UMap() { for (uint32_t j : D->ord) d[D->ms[j] * U + D->us[j]] = D->rs[j]; }
    uint64_t trav() const { uint64_t s = 0; for (auto& kv : d) s += kv.second; return s; }
    int look(uint32_t m, uint32_t u) const { auto it = d.find(m * U + u); return it == d.end() ? -1 : it->second; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { d[m * U + u] = r; }
    static const uint32_t nL = 500000, nI = 300000; };
struct StdMap { std::map<uint32_t, uint8_t> d;
    StdMap() { for (uint32_t j : D->ord) d[D->ms[j] * U + D->us[j]] = D->rs[j]; }
    uint64_t trav() const { uint64_t s = 0; for (auto& kv : d) s += kv.second; return s; }
    int look(uint32_t m, uint32_t u) const { auto it = d.find(m * U + u); return it == d.end() ? -1 : it->second; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { d[m * U + u] = r; }
    static const uint32_t nL = 500000, nI = 200000; };
struct Dense { std::vector<uint8_t> g;
    Dense() : g((size_t)U * M, 0) { for (uint32_t i = 0; i < N; ++i) g[D->ms[i] * U + D->us[i]] = D->rs[i]; }
    uint64_t trav() const { uint64_t s = 0; for (uint8_t v : g) if (v) s += v; return s; }
    int look(uint32_t m, uint32_t u) const { uint8_t v = g[m * U + u]; return v ? v : -1; }
    void ins(uint32_t m, uint32_t u, uint8_t r) { g[m * U + u] = r; }
    static const uint32_t nL = 2000000, nI = 2000000; };
static double out[5];
static volatile uint64_t sink;
template <class S> static void bench(int rep) {
    S* s = new S(); Rng R{99}; uint64_t tot = 0;
    double t0 = now_ms(); for (int i = 0; i < rep; ++i) { tot = s->trav(); sink += tot; } double t1 = now_ms(); out[0] = (t1 - t0) * 1e6 / rep / N; out[3] = (double)tot;
    std::vector<uint32_t> q(S::nL); for (auto& x : q) x = R.below(N); uint32_t hit = 0;
    t0 = now_ms(); for (uint32_t j : q) if (s->look(D->ms[j], D->us[j]) > 0) ++hit; t1 = now_ms(); out[1] = (t1 - t0) * 1e6 / S::nL; out[4] = hit == S::nL;
    std::vector<uint32_t> am(S::nI), au(S::nI); for (uint32_t i = 0; i < S::nI; ++i) { am[i] = R.below(M); au[i] = R.below(U); }
    t0 = now_ms(); for (uint32_t i = 0; i < S::nI; ++i) s->ins(am[i], au[i], 1 + i % 5); t1 = now_ms(); out[2] = (t1 - t0) * 1e6 / S::nI;
    delete s;
}
extern "C" __attribute__((export_name("run"))) double* run(int kind) {
    if (!D) gen();
    switch (kind) { case 0: bench<Csr>(300); break; case 1: bench<VecVec>(300); break; case 2: bench<Static>(300); break; case 3: bench<Flat>(300); break;
        case 4: bench<MyList>(30); break; case 5: bench<UMap>(30); break; case 6: bench<StdMap>(30); break; default: bench<Dense>(10); }
    return out;
}
