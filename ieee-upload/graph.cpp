// ======================================================================
// BellmanFord.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2015-02-23
 * License: CC0
 * Source: http://en.wikipedia.org/wiki/Bellman-Ford_algorithm
 * Description: Calculates shortest paths from $s$ in a graph that might have negative edge weights.
 * Unreachable nodes get dist = INF; nodes reachable through negative-weight cycles get dist = -INF.
 * Assumes $V^2 \max |w_i| < \tilde{} 2^{63}$.
 * Usage: vt<Node> nd(n); vt<Ed> eds = {{a, b, w}}; // directed
 *  bellmanFord(nd, eds, s); // dist in nd[v].dist
 * Time: O(VE)
 * Status: Tested on kattis:shortestpath3
 */

struct Ed { int a, b, w, s() { return a < b ? a : -a; }};
struct Node { ll dist = INF; int prev = -1; };

void bellmanFord(vt<Node> &nodes, vt<Ed> &eds, int s) {
    nodes[s].dist = 0;
    sort(all(eds), [] (Ed a, Ed b) { return a.s() < b.s(); });

    int lim = size(nodes) / 2 + 2; // /3 + 100 with shuffled vertices
    F0R (i, lim) for (Ed ed : eds) {
        Node cur = nodes[ed.a], &dest = nodes[ed.b];
        if (abs(cur.dist) == INF) continue;
        ll d = cur.dist + ed.w;
        if (d < dest.dist) {
            dest.prev = ed.a;
            dest.dist = (i < lim - 1 ? d : -INF);
        }
    }
    F0R (i, lim) for (Ed e : eds) {
        if (nodes[e.a].dist == -INF)
            nodes[e.b].dist = -INF;
    }
}

// ======================================================================
// FloydWarshall.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2016-12-15
 * License: CC0
 * Source: http://en.wikipedia.org/wiki/Floyd–Warshall_algorithm
 * Description: Calculates all-pairs shortest path in a directed graph that might have negative edge weights.
 * Input is an distance matrix $m$, where $m[i][j] = \texttt{INF}$ if $i$ and $j$ are not adjacent.
 * As output, $m[i][j]$ is set to the shortest distance between $i$ and $j$, \texttt{INF} if no path,
 * or \texttt{-INF} if the path goes through a negative-weight cycle.
 * Time: O(N^3)
 * Status: slightly tested
 */

void floydWarshall(vt<vt<ll>>& m) {
    int n = size(m);
    F0R (i, n) m[i][i] = min(m[i][i], 0LL);
    F0R (k, n) F0R (i, n) F0R (j, n)
        if (m[i][k] != INF && m[k][j] != INF)
            m[i][j] = min(m[i][j], max(m[i][k] + m[k][j], -INF));
    F0R (k, n) if (m[k][k] < 0) F0R (i, n) F0R (j, n)
        if (m[i][k] != INF && m[k][j] != INF) m[i][j] = -INF;
}

// ======================================================================
// Dinic.h
// ======================================================================
/**
 * Author: chilli
 * Date: 2019-04-26
 * License: CC0
 * Source: https://cp-algorithms.com/graph/dinic.html
 * Description: Flow algorithm with complexity $O(VE\log U)$ where $U = \max |\text{cap}|$.
 * $O(\min(E^{1/2}, V^{2/3})E)$ if $U = 1$; $O(\sqrt{V}E)$ for bipartite matching.
 * Usage: init(n); ae(a, b, c, rcap = 0); // rcap = c: undirected
 *  calc(s, t) once per graph.
 * Status: Tested on SPOJ FASTFLOW and SPOJ MATCHING, stress-tested
 */

struct Dinic {
    struct Edge {
        int to, rev;
        ll c, oc;
        // ll flow() { return max(oc - c, 0LL); } // if you need flows
    };
    vi lvl, ptr, q;
    vt<vt<Edge>> adj;

    void init(int n) {
        lvl = ptr = q = vi(n);
        adj.resize(n);
    }

    void ae(int a, int b, ll c, ll rcap = 0) {
        adj[a].pb({b, size(adj[b]), c, c});
        adj[b].pb({a, size(adj[a]) - 1, rcap, rcap});
    } // <hash>
    ll dfs(int v, int t, ll f) {
        if (v == t || !f) return f;
        for (int& i = ptr[v]; i < size(adj[v]); i++) {
            auto &[to, rev, c, _] = adj[v][i];
            if (lvl[to] == lvl[v] + 1) {
                if (ll p = dfs(to, t, min(f, c))) {
                    c -= p, adj[to][rev].c += p;
                    return p;
                }
            }
        }
        return 0;
    } // <hash>
    ll calc(int s, int t) {
        ll flow = 0; q[0] = s;
        F0R (L, 31) do { // 'int L = 30' maybe faster for random data
            lvl = ptr = vi(size(q));
            int qi = 0, qe = lvl[s] = 1;
            while (qi < qe && !lvl[t]) {
                int v = q[qi++];
                for (Edge e : adj[v])
                    if (!lvl[e.to] && e.c >> (30 - L))
                        q[qe++] = e.to, lvl[e.to] = lvl[v] + 1;
            }
            while (ll p = dfs(s, t, LLONG_MAX)) flow += p;
        } while (lvl[t]);
        return flow;
    }
    // bool left_of_min_cut(int a) { return lvl[a] != 0; }
};

// ======================================================================
// MinCostMaxFlow.h
// ======================================================================
/**
 * Author: Stanford
 * Date: Unknown
 * Source: Stanford Notebook
 * Description: Min-cost max-flow.
 *  If costs can be negative, call setpi before maxflow, but note that negative cost cycles are not supported.
 *  To obtain the actual flow, look at positive values only.
 *  The edge added by \texttt{ae(u, ...)} is \texttt{ed[u][k]}, where \texttt{k = size(ed[u])} before the call.
 * Status: Tested on kattis:mincostmaxflow, stress-tested against another implementation
 * Time: $O(F E \log(V))$ where F is max flow. $O(VE)$ for setpi.
 */

// #include <bits/extc++.h> /// include-line, keep-include

struct MCMF {
    struct edge {
        int from, to, rev;
        ll cap, cost, flow;
    };
    int n;
    vt<vt<edge>> ed;
    vi seen;
    vl dist, pi;
    vt<edge*> par; // <hash>

    MCMF(int n) : n(n), ed(n), seen(n), dist(n), pi(n), par(n) {}

    void ae(int from, int to, ll cap, ll cost) {
        if (from == to) return;
        ed[from].pb({from, to, size(ed[to]),
            cap, cost, 0});
        ed[to].pb({ to, from, size(ed[from]) - 1,
            0, -cost, 0});
    }

    void path(int s) {
        fill(all(seen), 0);
        fill(all(dist), INF);
        dist[s] = 0; ll di;

        __gnu_pbds::priority_queue<pair<ll, int>> q;
        vt<decltype(q)::point_iterator> its(n);
        q.push({ 0, s }); // <hash>

        while (!q.empty()) {
            s = q.top().second; q.pop();
            seen[s] = 1; di = dist[s] + pi[s];
            for (edge& e : ed[s]) if (!seen[e.to]) {
                ll val = di - pi[e.to] + e.cost;
                if (e.cap - e.flow > 0 && val < dist[e.to]) {
                    dist[e.to] = val;
                    par[e.to] = &e;
                    if (its[e.to] == q.end())
                        its[e.to] = q.push({ -dist[e.to], e.to });
                    else
                        q.modify(its[e.to], { -dist[e.to], e.to });
                }
            }
        }
        F0R (i, n) pi[i] = min(pi[i] + dist[i], INF);
    } // <hash>

    pl maxflow(int s, int t) {
        ll totflow = 0, totcost = 0;
        while (path(s), seen[t]) {
            ll fl = INF;
            for (edge* x = par[t]; x; x = par[x->from])
                fl = min(fl, x->cap - x->flow);

            totflow += fl;
            for (edge* x = par[t]; x; x = par[x->from]) {
                x->flow += fl;
                ed[x->to][x->rev].flow -= fl;
            }
        }
        F0R (i, n) for (edge& e : ed[i]) totcost += e.cost * e.flow;
        return {totflow, totcost / 2};
    }

    // If some costs can be negative, call this before maxflow:
    // void setpi(int s) { // (otherwise, leave this out)
    //     fill(all(pi), INF); pi[s] = 0;
    //     int it = n, ch = 1; ll v;
    //     while (ch-- && it--)
    //         F0R (i, n) if (pi[i] != INF)
    //             for (edge& e : ed[i]) if (e.cap)
    //                 if ((v = pi[i] + e.cost) < pi[e.to])
    //                     pi[e.to] = v, ch = 1;
    //     assert(it >= 0); // negative cost cycle
    // }
};

// ======================================================================
// hopcroftKarp.h
// ======================================================================
/**
 * Author: idk
 * Date: 2025-09-01
 * License: CC0
 * Source: i forgot
 * Description: Fast incremental bipartite matching. Zero-indexed.
 * Usage: Matching M(m); // m = size of rhs
 *  M.add(nbrs); // next lhs node (0, 1, ..); 1 if matching grew
 *  M[j]; // lhs node matched to rhs j, or -1
 * Time: O(\sqrt{V}E)
 * Status: tested i thinks
 */

struct Matching : vi {
    vt<vi> adj;
    vi rank, low, pos, vis, seen;
    int k{0};
    // n = size of rhs
    Matching(int n) : vi(n, -1), rank(n) {}
    bool add(vi vec) {
        adj.pb(std::move(vec));
        low.pb(0), pos.pb(0), vis.pb(0); // <hash>
        if (size(adj.back())) {
            int i = k;
        nxt:
            seen.clear();
            if (dfs(size(adj) - 1, ++k - i)) return 1;
            for (auto &v : seen) for (auto &e : adj[v]) {
                if (rank[e] < inf && vis[at(e)] < k) goto nxt;
            }
            for (auto &v : seen) {
                low[v] = inf;
                for (auto &w : adj[v]) rank[w] = inf;
            }
        }
        return 0;
    } // <hash>
    bool dfs(int v, int g) {
        if (vis[v] < k) vis[v] = k, seen.pb(v);
        while (low[v] < g) {
            int e = adj[v][pos[v]];
            if (at(e) != v && low[v] == rank[e]) {
                rank[e]++;
                if (at(e) == -1 || dfs(at(e), rank[e])) {
                    return at(e) = v, 1;
                }
            } else if (++pos[v] == size(adj[v])) {
                pos[v] = 0; low[v]++;
            }
        }
        return 0;
    }
};

// ======================================================================
// SCC2.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2025-09-01
 * License: CC0
 * Source: idk
 * Description: Finds strongly connected components in a
 * directed graph. \texttt{comps} lists one representative per
 * SCC in topological order (condensation edges go left to right).
 * Usage: SCC sc(n, adj); // sc.comp[v] = representative of v
 * Time: O(E + V)
 * Status: stress-tested
 */

using G = vt<vi>; // vt<basic_string<int>> faster
struct SCC {
    int ti = 0; G &adj;
    vi disc, comp, stk, comps;
    SCC(int n, G &adj) : adj(adj), disc(n), comp(n, -1) {
        F0R (i, n) if (!disc[i]) dfs(i);
        reverse(all(comps));
    }
    int dfs(int u) {
        int low = disc[u] = ++ti;
        stk.pb(u);
        for (int v : adj[u]) if (comp[v] == -1)
            low = min(low, disc[v] ?: dfs(v));
        if (low == disc[u]) {
            comps.pb(u);
            for (int y = -1; y != u;)
                comp[y = stk.back()] = u, stk.pop_back();
        }
        return low;
    }
};

// ======================================================================
// BiconnectedComponents.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2017-04-17
 * License: CC0
 * Source: folklore
 * Description: Finds all biconnected components in an undirected graph.
 *  In a biconnected component there are at least two internally disjoint paths between any two nodes (a cycle exists through them). 
 *  Note that a node can be in several components. 
 *  An edge in no component is a bridge or a self-loop.
 *  Note that degree 0 nodes are not considered components. 
 * Usage: BCC b; b.init(n, E); // E: vt<pi> lvalue, 0-indexed
 *  b.comps[k]: indices into E of block k; b.is_bridge[i]: E[i].
 * Time: O(E + V)
 * Status: tested on yosupo
 */

struct BCC {
    int t;
    vt<vt<pi>> adj;
    vt<vi> comps; // lists of edges of bcc
    vi tin, stk, is_bridge; // stk for bcc only
    // vi is_art;

    void init(int n, vt<pi> &edges) {
        int m = size(edges);
        adj.resize(n);
        F0R (i, m) {
            auto [u, v] = edges[i];
            adj[u].pb({v, i});
            adj[v].pb({u, i});
        }
        t = 0;
        tin.resize(n);
        // is_art.resize(n);
        is_bridge.resize(m);
        F0R (u, n) if (!tin[u]) dfs(u, -1);
        // if we include bridges as 2-node bcc
        // F0R (i, m) if (is_bridge[i]) comps.pb({i});
    }

    int dfs(int u, int par) {
        int me = tin[u] = ++t, dp = me;
        // int cnt = (par != -1); // art
        for (auto [v, ei] : adj[u]) if (ei != par) {
            if (tin[v]) {
                dp = min(dp, tin[v]);
                if (tin[v] < me) stk.pb(ei); // bcc
            } else {
                int si = size(stk), up = dfs(v, ei);
                dp = min(dp, up);
                // cnt += up >= me; // art
                if (up == me) { // bcc
                    stk.pb(ei);
                    comps.pb({si + all(stk)});
                    stk.resize(si);
                } else if (up < me) stk.pb(ei); // bcc
                if (up > me) is_bridge[ei] = 1; // bridges
            }
        }
        // is_art[u] = cnt >= 2; // art
        return dp;
    }
};

// ======================================================================
// 2sat.h
// ======================================================================
/**
 * Author: Emil Lenngren, Simon Lindholm
 * Date: 2011-11-29
 * License: CC0
 * Source: folklore
 * Description: Calculates a valid assignment to boolean variables a, b, c,... to a 2-SAT problem,
 * so that an expression of the type $(a||b)\&\&(!a||c)\&\&(d||!b)\&\&...$
 * becomes true, or reports that it is unsatisfiable.
 * Negated variables are represented by bit-inversions (\texttt{\tilde{}x}).
 * Usage:
 *  TwoSAT ts{number of boolean variables};
 *  ts.either(0, \tilde3); // var 0 is true or var 3 is false
 *  ts.force(2); // var 2 is true
 *  ts.at_most_one({0,\tilde1,2}); // <= 1 of vars 0, \tilde1 and 2 are true
 *  ts.solve(); // returns the assignment; empty iff unsatisfiable
 *  ts.implies(a, b); ts.tie(a, b); // a => b; a == b
 *  ts.exactly_one(a, b); ts.nand(a, b); // a xor b; not both
 *  int v = ts.add(); // new variable id
 * Time: O(N+E), where N is the number of boolean variables, and E is the number of clauses.
 * Status: stress-tested
 */

#include "SCC2.h"

struct TwoSAT {
    int n;
    vt<pi> edges;
    int add() { return n++; }
    void either(int x, int y) { // x | y
        x = max(2 * x, -1 - 2 * x); // ~(2 * x)
        y = max(2 * y, -1 - 2 * y); // ~(2 * y)
        edges.pb({x, y});
    }
    void implies(int x, int y) { either(~x, y); }
    void force(int x) { either(x, x); }
    void exactly_one(int x, int y) {
        either(x, y), either(~x, ~y);
    }
    void tie(int x, int y) {
        implies(x, y), implies(~x, ~y);
    }
    void nand(int x, int y ) { either(~x, ~y); }
    void at_most_one(const vi &li) {
        if (size(li) <= 1) return;
        int cur = ~li[0];
        FOR (i, 2, size(li)) {
            int next = add();
            either(cur, ~li[i]);
            either(cur, next);
            either(~li[i], next);
            cur = ~next;
        }
        either(cur, ~li[1]);
    }
    vt<bool> solve() {
        G adj(2 * n);
        for (auto& e : edges) {
            adj[e.f ^ 1].pb(e.s);
            adj[e.s ^ 1].pb(e.f);
        }
        SCC scc(2 * n, adj); // <hash>
        reverse(all(scc.comps)); // reverse topo order
        for (int i = 0; i < 2 * n; i += 2)
            if (scc.comp[i] == scc.comp[i ^ 1]) return {};
        vi tmp(2 * n);
        for (auto i : scc.comps) {
            if (!tmp[i]) tmp[i] = 1, tmp[scc.comp[i ^ 1]] = -1;
        }
        vt<bool> ans(n);
        F0R (i, n) ans[i] = tmp[scc.comp[2 * i]] == 1;
        return ans;
    }
};

// ======================================================================
// EulerWalk.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2025-09-01
 * License: CC0
 * Source: idk
 * Description: Eulerian undirected/directed path/cycle algorithm.
 * For edges, push the edge u came from instead of current node.
 * First, the graph (after removing directivity) must be connected.
 * For undirected graphs, a tour exists when all nodes have even degree.
 * For directed graphs, a tour exists when all nodes have equal in and out degree.
 * For trails, the condition is the same as if you added an edge from t -> s.
 * Usage: adj.assign(n, {}); used.assign(m, 0);
 * adj[u].pb({v, id}); // id in [0, m), undirected: add both ends
 * dfs(s); reverse(all(ret)); // walk from s, s = trail start
 * Time: O(V + E)
 * Status: no way this doesn't work
 */

int n, m;
vt<vt<pi>> adj;
vi ret, used;

//
void dfs(int u) {
    while (size(adj[u])) {
        auto [v, ei] = adj[u].back();
        adj[u].pop_back();
        if (used[ei]++) continue;
        dfs(v);
    }
    ret.pb(u);
}

// ======================================================================
// LCA.h
// ======================================================================
/**
 * Author: chilli, pajenegod
 * Date: 2020-02-20
 * License: CC0
 * Source: Folklore
 * Description: Data structure for computing lowest common ancestors in a tree
 * (with 0 as root). adj is an adjacency list of the tree, either directed
 * or undirected.
 * Usage: LCA lca(adj); lca(u, v);
 * Time: $O(N \log N + Q)$
 * Status: stress-tested
 */

#include "../data-structures/SparseTable.h"

struct LCA {
    int t = 0;
    vi time, path, ret;
    RMQ<int> rmq;

    LCA(vt<vi>& adj) : time(size(adj)) {
        dfs(0, -1, adj);
        if (size(ret)) rmq.init(ret);
    }
    void dfs(int u, int p, vt<vi> &adj) {
        time[u] = t++;
        for (int v : adj[u]) if (v != p) {
            path.pb(u), ret.pb(time[u]);
            dfs(v, u, adj);
        }
    }

    int operator()(int u, int v) {
        if (u == v) return u;
        tie(u, v) = minmax(time[u], time[v]);
        return path[rmq.query(u, v)];
    }
};

// ======================================================================
// HLD.h
// ======================================================================
/**
 * Author: Benjamin Qi, Oleksandr Kulkov, chilli
 * Date: 2020-01-12
 * License: CC0
 * Source: https://codeforces.com/blog/entry/53170, https://github.com/bqi343/USACO/blob/master/Implementations/content/graphs%20(12)/Trees%20(10)/HLD%20(10.3).h
 * Description: Decomposes a tree into vertex disjoint heavy paths and light
 * edges such that the path from any leaf to the root contains at most log(n)
 * light edges. \texttt{process(u, v, op)} calls \texttt{op(l, r)} on
 * $O(\log N)$ half-open ranges of positions covering the u--v path; pair it
 * with any range structure indexed by \texttt{pos}; op must be commutative.
 * Subtree of u is \texttt{[pos[u] + in\_edges, pos[u] + sz[u])}.
 * in\_edges true stores edge (par[v], v) at \texttt{pos[v]}
 * (the range for a path skips the LCA). Takes the full adjacency list;
 * root must be 0.
 * Time: O((\log N)^2)
 * Status: stress-tested against old HLD
 */

template<bool in_edges> struct HLD {
    int n, time;
    vt<vi> adj;
    vi par, root, sz, pos;
    HLD(vt<vi> &adj) : n(size(adj)), time(0), adj(adj), par(n, -1), root(n), sz(n), pos(n) {
        dfs_sz(0);
        dfs_hld(0);
    } // <hash>
    void dfs_sz(int u) {
        sz[u] = 1;
        for (int& v : adj[u]) {
            par[v] = u;
            adj[v].erase(find(all(adj[v]), u));
            dfs_sz(v);
            sz[u] += sz[v];
            if (sz[v] > sz[adj[u][0]]) swap(v, adj[u][0]);
        }
    } // <hash>
    void dfs_hld(int u) {
        pos[u] = time++;
        for (int& v : adj[u]) {
            root[v] = (v == adj[u][0] ? root[u] : v);
            dfs_hld(v);
        }
    }
    template <class Op>
    void process(int u, int v, Op op) {
        for (; ; v = par[root[v]]) {
            if (pos[u] > pos[v]) swap(u, v);
            if (root[u] == root[v]) break;
            op(pos[root[v]], pos[v] + 1);
        }
        op(pos[u] + in_edges, pos[v] + 1); // u is lca
    }
    int lca(int u, int v) {
        for (; root[u] != root[v]; v = par[root[v]])
            if (pos[u] > pos[v]) swap(u, v);
        return pos[u] < pos[v] ? u : v;
    }
};

// ======================================================================
// CentroidDecomp.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2025-09-13
 * License: CC0
 * Source: some cf blog
 * Description: Order to process vertices in: dfs from each, stopping
 * at already processed ones.
 * Time: O(N)
 * Status: true
 */


vt<pi> ord;
auto dfs1 = [&] (auto &&self, int u, int p) -> int {
    int msk1 = 0, msk2 = 0;
    for (int v : adj[u]) if (v - p) {
        int res = self(self, v, u);
        msk2 |= msk1 & res;
        msk1 |= res;
    }
    int res = (msk1 | ((1 << __lg(2 * msk2 + 1)) - 1)) + 1;
    ord.pb({-__builtin_ctz(res), u});
    return res;
};
dfs1(dfs1, 0, -1);
sort(all(ord));
