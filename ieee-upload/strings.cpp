// ======================================================================
// KMP.h
// ======================================================================
/**
 * Author: Johan Sannemo
 * Date: 2016-12-15
 * License: CC0
 * Description: pfun[x] computes the length of the longest prefix of s that ends at x,
 * other than s[0...x] itself (abacaba -> 0010123).
 * match(s, pat) returns the start of each occurrence of pat in s; pat nonempty.
 * Time: O(n)
 * Status: Tested on kattis:stringmatching
 */

vi pfun(const string& s) { 
    vi p(size(s));
    FOR (i, 1, size(s)) {
        int g = p[i - 1];
        while (g && s[i] != s[g]) g = p[g - 1];
        p[i] = g + (s[i] == s[g]);
    }
    return p;
}

vi match(const string &s, const string &pat) {
    vi p = pfun(pat + '\0' + s), res;
    FOR (i, size(p) - size(s), size(p))
        if (p[i] == size(pat)) res.pb(i - 2 * size(pat));
    return res;
}

// ======================================================================
// Zfunc.h
// ======================================================================
/**
 * Author: chilli
 * License: CC0
 * Description: z[i] computes the length of the longest common prefix of s[i:] and s,
 * except z[0] = 0. (abacaba -> 0010301)
 * Usage: vi z = Z(s); occurrences of p in t: Z(p + '\textbackslash0' + t),
 *  at j iff z[size(p) + 1 + j] >= size(p)
 * Time: O(n)
 * Status: stress-tested
 */

vi Z(const string& S) {
    vi z(size(S));
    int l = -1, r = -1;
    FOR (i, 1, size(S)) {
        z[i] = i >= r ? 0 : min(r - i, z[i - l]);
        while (i + z[i] < size(S) && S[i + z[i]] == S[z[i]])
            z[i]++;
        if (i + z[i] > r)
            l = i, r = i + z[i];
    }
    return z;
}

// ======================================================================
// BigMod.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2015-03-15
 * License: CC0
 * Source: own work
 * Description: Type H: integers mod $2^{64}-1$ with $+, -, *, ==, <$. Hash base C.
 * Status: stress-tested
 */

// Arithmetic mod 2^64-1. 2x slower than mod 2^64 and more
// code, but works on evil test data (e.g. Thue-Morse, where
// ABBA... and BAAB... of length 2^10 hash the same mod 2^64).
// "using H = ull;" instead if you think test data is random,
// or work mod 10^9+7 if the Birthday paradox is not a problem.
using ull = unsigned long long;
struct H {
    ull x; H(ull x = 0) : x(x) {}
    H operator+(H o) { return x + o.x + (x + o.x < x); }
    H operator-(H o) { return *this + ~o.x; }
    H operator*(H o) { auto m = (__uint128_t) x * o.x;
        return H((ull) m) + (ull) (m >> 64); }
    ull get() const { return x + !~x; }
    #define op(o) bool operator o (H oth) const { return get() o oth.get(); }
    op(==) op(<)
};
#undef op

static const H C = (ll) 1e11 + 3; // (order ~ 3e9; random also ok)

// ======================================================================
// Hashing.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2015-03-15
 * License: CC0
 * Source: own work
 * Description: Substring hashes of a string or vector of values $\ge 0$.
 *  Skip the stuff that starts with r if you don't care about reverse hashes etc.
 * Usage:
 *  HashInterval h(s); // s is an lvalue
 *  h.hash_interval(l, r); // hash of s[l, r)
 *  h.rhash_interval(l, r); // hash of reversed s[l, r)
 *  // s[l, r) is a palindrome iff the two are equal
 *  get_hashes(s, len); // hashes of all windows of length len
 *  hash_string(s);
 * Status: stress-tested
 */

#include "BigMod.h"

struct HashInterval {
    vt<H> ha, pw, rha;
    template<class T>
    HashInterval(T& str) : ha(size(str) + 1), pw(ha), rha(ha) {
        pw[0] = 1;
        F0R (i, size(str)) {
            ha[i + 1] = ha[i] * C + str[i] + 1;
            pw[i + 1] = pw[i] * C;
        }
        ROF (i, 0, size(str)) rha[i] = rha[i + 1] * C + str[i] + 1;
    } // <hash>
    H hash_interval(int l, int r) { // hash [l, r)
        return ha[r] - ha[l] * pw[r - l];
    }
    H rhash_interval(int l, int r) { // hash of reversed [l, r)
        return rha[l] - rha[r] * pw[r - l];
    }
};

// get all hashes of length <len>
template<class T>
vt<H> get_hashes(T& str, int length) {
    if (size(str) < length) return {};
    H h = 0, pw = 1;
    F0R (i, length) h = h * C + str[i] + 1, pw = pw * C;
    vt<H> ret = {h};
    FOR (i, length, size(str)) {
        ret.pb(h = h * C + str[i] + 1
            - pw * (str[i - length] + 1));
    }
    return ret;
}

template<class T>
H hash_string(T& s) {
    H h = 0;
    for (auto c : s) h = h * C + c + 1;
    return h;
}

// ======================================================================
// Manacher.h
// ======================================================================
/**
 * Author: User adamant on CodeForces
 * Source: http://codeforces.com/blog/entry/12143
 * Description: p[0][i] = k: s[i-k, i+k) is the longest even palindrome (length 2k).
 *  p[1][i] = k: s[i-k, i+k] is the longest odd palindrome (length 2k+1).
 * Time: O(N)
 * Status: Stress-tested
 */

array<vi, 2> manacher(const string &s) {
    int n = size(s);
    array<vi, 2> p = {vi(n + 1), vi(n)};
    F0R (z, 2) for (int i = 0, l = 0, r = 0; i < n; i++) {
        int t = r - i + !z;
        if (i < r) p[z][i] = min(t, p[z][l + t]);
        int L = i - p[z][i], R = i + p[z][i] - !z;
        while (L >= 1 && R + 1 < n && s[L - 1] == s[R + 1])
            p[z][i]++, L--, R++;
        if (R > r) l = L, r = R;
    }
    return p;
}

// ======================================================================
// SuffixArray.h
// ======================================================================
/**
 * Author: 罗穗骞, chilli
 * Date: 2019-04-11
 * License: Unknown
 * Source: Suffix array - a powerful tool for dealing with strings
 * (Chinese IOI National team training paper, 2009)
 * Description: Builds suffix array for a string.
 * \texttt{sa[i]} is the starting index of the suffix which
 * is $i$'th in the sorted suffix array.
 * The returned vector is of size $n+1$, and \texttt{sa[0] = n}.
 * The \texttt{lcp} array contains longest common prefixes for
 * neighbouring strings in the suffix array:
 * \texttt{lcp[i] = lcp(sa[i], sa[i-1])}, \texttt{lcp[0] = 0}.
 * For $i<j$, \texttt{lcp(sa[i], sa[j])} is the min of \texttt{lcp[i+1..j]}.
 * The input string must not contain any nul chars. For integer
 * input pass lim > max value (costs O(lim)); values in [1, lim)
 * (bytes >= 128 under signed char also break the counting sort).
 * Distinct substrings: $n(n+1)/2 - \sum$ lcp; longest repeated
 * substring: max lcp. Longest common substring of $a$, $b$: build on
 * $a + \texttt{'\textbackslash 1'} + b$ and take the max lcp of adjacent
 * suffixes starting in different strings (not at the separator).
 * Time: O(N \log N)
 * Status: stress-tested
 */

struct SuffixArray {
    vi sa, lcp;
    SuffixArray(string s, int lim = 256) { // vi s for ints
        s.pb(0); int n = size(s), k = 0, a, b;
        vi x(all(s)), y(n), ws(max(n, lim));
        sa = lcp = y, iota(all(sa), 0);
        for (int j = 0, p = 0; p < n; j = max(1, j * 2), lim = p) {
            p = j, iota(all(y), n - j);
            F0R (i, n) if (sa[i] >= j) y[p++] = sa[i] - j;
            fill(all(ws), 0);
            F0R (i, n) ws[x[i]]++;
            FOR (i, 1, lim) ws[i] += ws[i - 1];
            for (int i = n; i--;) sa[--ws[x[y[i]]]] = y[i];
            swap(x, y), p = 1, x[sa[0]] = 0;
            FOR (i, 1, n) a = sa[i - 1], b = sa[i], x[b] =
                (y[a] == y[b] && y[a + j] == y[b + j]) ? p - 1 : p++;
        }
        for (int i = 0, j; i < n - 1; lcp[x[i++]] = k)
            for (k && k--, j = sa[x[i] - 1];
                    s[i + k] == s[j + k]; k++);
    }
};

// ======================================================================
// AhoCorasick.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2015-02-18
 * License: CC0
 * Source: marian's (TC) code
 * Description: Aho-Corasick automaton, used for multiple pattern matching.
 * Initialize with AhoCorasick ac(pat); the automaton start node will be at index 0.
 * find(word) returns for each position the index of the longest word that ends there, or -1 if none.
 * findAll(pat, word) finds all words (up to $N \sqrt N$ many if no duplicate patterns)
 * that start at each position (shortest first).
 * Duplicate patterns are allowed; empty patterns are not.
 * To find the longest words that start at each position, reverse all input.
 * For large alphabets, split each symbol into chunks, with sentinel bits for symbol boundaries.
 * Time: construction takes $O(26N)$, where $N =$ sum of length of patterns.
 * find(x) is $O(N)$, where N = length of x. findAll is $O(NM)$.
 * Status: stress-tested
 */

struct AhoCorasick {
    enum {alpha = 26, first = 'A'}; // 'a' for lowercase
    struct Node {
		// (nmatches is optional)
        int back, next[alpha], start = -1, end = -1, nmatches = 0;
        Node(int v) { memset(next, v, sizeof(next)); }
    }; // <hash>
    vt<Node> N;
    vi backp;
    void insert(string& s, int j) {
        assert(!s.empty());
        int n = 0;
        for (char c : s) {
            int& m = N[n].next[c - first];
            if (m == -1) { n = m = size(N); N.emplace_back(-1); }
            else n = m;
        } // <hash>
        if (N[n].end == -1) N[n].start = j;
        backp.pb(N[n].end);
        N[n].end = j;
        N[n].nmatches++;
    }
    AhoCorasick(vt<string>& pat) : N(1, -1) {
        F0R (i, size(pat)) insert(pat[i], i);
        N[0].back = size(N);
        N.emplace_back(0); // <hash>

        queue<int> q;
        for (q.push(0); !q.empty(); q.pop()) {
            int n = q.front(), prev = N[n].back;
            F0R (i, alpha) {
                int &ed = N[n].next[i], y = N[prev].next[i];
                if (ed == -1) ed = y;
                else {
                    N[ed].back = y;
                    (N[ed].end == -1 ? N[ed].end : backp[N[ed].start])
                        = N[y].end;
                    N[ed].nmatches += N[y].nmatches;
                    q.push(ed);
                }
            }
        } // <hash>
    }
    vi find(string word) {
        int n = 0;
        vi res; // ll count = 0;
        for (char c : word) {
            n = N[n].next[c - first];
            res.pb(N[n].end);
			// count += N[n].nmatches;
        }
        return res;
    } // <hash>
    vt<vi> findAll(vt<string>& pat, string word) {
        vi r = find(word);
        vt<vi> res(size(word));
        F0R (i, size(word)) {
            int ind = r[i];
            while (ind != -1) {
                res[i - size(pat[ind]) + 1].pb(ind);
                ind = backp[ind];
            }
        }
        return res;
    }
};
