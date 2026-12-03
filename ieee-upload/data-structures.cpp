// ======================================================================
// OrderStatisticTree.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2016-03-22
 * License: CC0
 * Source: hacKIT, NWERC 2015
 * Description: A set (not multiset!) with support for finding the n'th
 * element, and finding the index of an element.
 * To get a map, change \texttt{null\_type}. Multiset: store pairs (x, id),
 * never \texttt{less\_equal}. \texttt{find\_by\_order(k)} is \texttt{end()} for
 * $k \ge$ size; \texttt{order\_of\_key(x)} counts elements $< x$.
 * Time: O(\log N)
 */

#include <bits/extc++.h> /** keep-include */
using namespace __gnu_pbds;

// MEGA WARNING: use A.swap(B) instead of swap(A, B)!
template<class T>
using Tree = tree<T, null_type, less<T>, rb_tree_tag,
    tree_order_statistics_node_update>;

void example() {
    Tree<int> t, t2; t.insert(8);
    auto it = t.insert(10).first;
    assert(it == t.lower_bound(9));
    assert(t.order_of_key(10) == 1);
    assert(t.order_of_key(11) == 2);
    assert(*t.find_by_order(0) == 8);
    t.join(t2); // assuming T < T2 or T > T2, merge t2 into t
}

// ======================================================================
// HashMap.h
// ======================================================================
/**
 * Author: Simon Lindholm, chilli
 * Date: 2018-07-23
 * License: CC0
 * Source: http://codeforces.com/blog/entry/60737
 * Description: Hash map with mostly the same API as unordered\_map, but \tilde
 * 3x faster. Uses 1.5x memory.
 * Initial capacity must be a power of 2 (if provided).
 */

#include <bits/extc++.h> /** keep-include */
// To use most bits rather than just the lowest ones:
struct chash { // large odd number for C
    const uint64_t C = ll(4e18 * acos(0)) | 71;
    ll operator()(ll x) const { return __builtin_bswap64(x * C); }
};
// for a set, use __gnu_pbds::null_type as the mapped (2nd) type
__gnu_pbds::gp_hash_table<ll, int, chash> h({}, {}, {}, {}, {1 << 16});

/** For CodeForces, or other places where hacking might be a problem:

const int RANDOM = chrono::high_resolution_clock::now().time_since_epoch().count();
struct chash { // To use most bits rather than just the lowest ones:
    const uint64_t C = ll(4e18 * acos(0)) | 71; // large odd number
    ll operator()(ll x) const { return __builtin_bswap64((x^RANDOM)*C); }
};
__gnu_pbds::gp_hash_table<ll, int, chash> h({},{},{},{}, {1 << 16});
*/

// ======================================================================
// FenwickTree.h
// ======================================================================
/**
 * Author: Lukas Polacek
 * Date: 2009-10-30
 * License: CC0
 * Source: folklore/TopCoder
 * Description: Computes partial sums a[0] + a[1] + ... + a[pos - 1], and updates single elements a[i],
 * taking the difference between the old and new value.
 * Time: Both operations are $O(\log N)$.
 * Status: Stress-tested
 */

struct FT {
    vl s;
    FT(int n) : s(n) {}
    void update(int pos, ll dif) { // a[pos] += dif
        for (; pos < size(s); pos |= pos + 1) s[pos] += dif;
    }
    ll query(int pos) { // sum of values in [0, pos)
        ll res = 0;
        for (; pos > 0; pos &= pos - 1) res += s[pos - 1];
        return res;
    }
    int lower_bound(ll sum) { // min pos st sum of [0, pos] >= sum
		// Returns n if no sum is >= sum, or -1 if empty sum is.
        if (sum <= 0) return -1;
        int pos = 0;
        for (int pw = 1 << 25; pw; pw >>= 1) {
            if (pos + pw <= size(s) && s[pos + pw - 1] < sum)
                pos += pw, sum -= s[pos - 1];
        }
        return pos;
    }
};

// ======================================================================
// SegmentTree.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2025-09-09
 * License: CC0
 * Source: idk
 * Description: Generic segment tree for associative operations. \texttt{id} is for the identity object.
 * Time: O(\log N)
 * Status: true
 */

struct Segtree {
    int n;
    vt<T> seg;
    void init(int _n) {
        for (n = 1; n < _n; n *= 2);
        seg.resize(2 * n, id);
    }
    void upd(int i, T v) {
        seg[i += n] = v;
        while (i /= 2) seg[i] = seg[2 * i] + seg[2 * i + 1];
    }
    T query(int l, int r) {
        T lhs = id, rhs = id;
        for (l += n, r += n; l < r; l /= 2, r /= 2) {
            if (l & 1) lhs = lhs + seg[l++];
            if (r & 1) rhs = seg[--r] + rhs;
        }
        return lhs + rhs;
    }
};

// ======================================================================
// LazySegtree.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2016-8-24
 * License: CC0
 * Source: me
 * Description: Generic lazy segment tree
 * Time: O(\log N).
 * Usage: Implement +, upd and id for Node object; += and id for Lazy object.
 *  seg[i] already includes lz[i], which is pending for the children.
 *  Node::upd may only use r - l.
 * Status: stress-tested
 */

struct Lazy {
    ll v;
    bool inc;
    void operator+=(const Lazy &b) {
        if (b.inc) v += b.v;
        else v = b.v, inc = false;
    }
};

struct Node {
    ll mx, sum;
    Node operator+(const Node &b) {
        return {max(mx, b.mx), sum + b.sum};
    }
    void upd(const Lazy &u, int l, int r) {
        if (!u.inc) mx = sum = 0;
        mx += u.v, sum += u.v * (r - l);
    }
};

const Lazy lid = {0, true};
const Node nid = {-INF, 0};

const int sz = 1 << 18;
struct Lazyseg {
    // nid has mx = -INF: range-assign or build() first
    vt<Node> seg = vt<Node>(2 * sz, nid);
    vt<Lazy> lz = vt<Lazy>(2 * sz, lid);
    void apply(int i, const Lazy &u, int l, int r) {
        seg[i].upd(u, l, r), lz[i] += u;
    }
    void push(int i, int l, int m, int r) {
        apply(2 * i, lz[i], l, m), apply(2 * i + 1, lz[i], m, r);
        lz[i] = lid;
    }
    void upd(int lo, int hi, const Lazy &u,
             int i = 1, int l = 0, int r = sz) {
        if (r <= lo || l >= hi) return;
        if (lo <= l && r <= hi) return apply(i, u, l, r);
        int m = (l + r) / 2;
        push(i, l, m, r);
        upd(lo, hi, u, 2 * i, l, m);
        upd(lo, hi, u, 2 * i + 1, m, r);
        seg[i] = seg[2 * i] + seg[2 * i + 1];
    }
    Node query(int lo, int hi, int i = 1, int l = 0, int r = sz) {
        if (r <= lo || l >= hi) return nid;
        if (lo <= l && r <= hi) return seg[i];
        int m = (l + r) / 2;
        push(i, l, m, r);
        return query(lo, hi, 2 * i, l, m)
            + query(lo, hi, 2 * i + 1, m, r);
    }
    // valid before any upd (then build()); after, query(i, i + 1)
    Node& operator[] (int i) {
        return seg[i + sz];
    }
    // void build() { // after filling (*this)[i]
    //     ROF (i, 1, sz) seg[i] = seg[2 * i] + seg[2 * i + 1];
    // }
};

// ======================================================================
// LiChaoTree.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2016-8-24
 * License: CC0
 * Source: me
 * Description: LiChao tree: min of lines at integer $x \in [0, sz)$; empty tree gives INF.
 * Time: O(\log N).
 * Usage: ptr root = 0; add(root, {m, c}); query(root, x). Max: add {-m, -c}, negate.
 * Status: stress-tested
 */

struct Line {
    ll m, c;
    ll operator()(ll x) {
        return m * x + c;
    }
};

const ll sz = 1ll << 30;

using ptr = struct Node*;
struct Node {
    Line line;
    ptr lc, rc;
};

// min tree (flip signs for max)
void add(ptr& n, Line loser, ll l = 0, ll r = sz) {
    if (n ? 0 : n = new Node{loser}) return;
    ll m = (l + r) / 2;
    if (loser(m) < n->line(m)) swap(loser, n->line);
    if (r - l == 1) return;
    if (loser(l) < n->line(l)) add(n->lc, loser, l, m);
    else add(n->rc, loser, m, r);
}

ll query(ptr n, ll x, ll l = 0, ll r = sz) {
    if (!n) return INF;
    ll m = (l + r) / 2;
    if (x < m) return min(n->line(x), query(n->lc, x, l, m));
    else return min(n->line(x), query(n->rc, x, m, r));
}

// ======================================================================
// SparseTable.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2016-8-24
 * License: CC0
 * Source: me
 * Description: Generic sparse table for idempotent operations.
 * Time: O(N \log N) build, O(1) query.
 * Usage: RMQ<int> t; t.init(v); t.query(l, r) on [l, r), r > l; edit the func define (min).
 * Memory: O(N \log N), 160MB for ll at N = 1e6.
 * Status: stress-tested
 */

template<class T> struct RMQ {
    #define func min
    vt<vt<T>> dp;
    void init(const vt<T>& v) {
        assert(size(v));
        dp.resize(__lg(size(v)) + 1, vt<T>(size(v)));
        copy(all(v), begin(dp[0]));
        for (int j = 1; 1 << j <= size(v); ++j) {
            for (int i = 0; i <= size(v) - (1 << j); i++)
                dp[j][i] = func(dp[j - 1][i],
                    dp[j - 1][i + (1 << (j - 1))]);
        }
    }
    T query(int l, int r) { // [l, r), r > l
        int d = __lg(r - l);
        return func(dp[d][l], dp[d][r - (1 << d)]);
    }
    #undef func
};

// ======================================================================
// UnionFind.h
// ======================================================================
/**
 * Author: Lukas Polacek
 * Date: 2009-10-26
 * License: CC0
 * Source: folklore
 * Description: Disjoint-set data structure.
 * Time: $O(\alpha(N))$
 */

struct UF {
    vi e;
    UF(int n) : e(n, -1) {}
    bool sameSet(int a, int b) { return find(a) == find(b); }
    int sz(int x) { return -e[find(x)]; }
    int find(int x) { return e[x] < 0 ? x : e[x] = find(e[x]); }
    bool join(int a, int b) {
        a = find(a), b = find(b);
        if (a == b) return false;
        if (e[a] > e[b]) swap(a, b);
        e[a] += e[b]; e[b] = a;
        return true;
    }
};

// ======================================================================
// LineContainer.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2017-04-20
 * License: CC0
 * Source: own work
 * Description: Container where you can add lines of the form mx+c, and query maximum values at points x.
 *  Useful for dynamic programming (``convex hull trick'').
 * Usage: add(m, c); query(x) = max m*x+c (x integer). Min: add(-m, -c), negate.
 * Time: O(\log N)
 * Status: stress-tested
 */

struct Line {
    mutable ll m, c, p;
    bool operator<(const Line& o) const { return m < o.m; }
    bool operator<(ll x) const { return p < x; }
};

struct LineContainer : multiset<Line, less<>> {
	// (for doubles, use inf = 1/.0, div(a,b) = a/b)
    static const ll inf = LLONG_MAX;
    ll div(ll a, ll b) { // floored division
        return a / b - ((a ^ b) < 0 && a % b); }
    bool isect(iterator x, iterator y) {
        if (y == end()) return x->p = inf, 0;
        if (x->m == y->m) x->p = x->c > y->c ? inf : -inf;
        else x->p = div(y->c - x->c, x->m - y->m);
        return x->p >= y->p;
    } // <hash>
    void add(ll m, ll c) {
        auto z = insert({m, c, 0}), y = z++, x = y;
        while (isect(y, z)) z = erase(z);
        if (x != begin() && isect(--x, y)) isect(x, y = erase(y));
        while ((y = x) != begin() && (--x)->p >= y->p)
            isect(x, erase(y));
    }
    ll query(ll x) {
        assert(!empty());
        auto l = *lower_bound(x);
        return l.m * x + l.c;
    }
};
