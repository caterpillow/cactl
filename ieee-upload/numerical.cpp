// ======================================================================
// Determinant.h
// ======================================================================
/**
 * Author: Simon Lindholm
 * Date: 2016-09-06
 * License: CC0
 * Source: folklore
 * Description: Calculates determinant of a matrix. Destroys the matrix.
 * Time: $O(N^3)$
 * Status: somewhat tested
 */

db det(vt<vt<db>>& a) {
    int n = size(a); db res = 1;
    F0R (i, n) {
        int b = i;
        FOR (j, i + 1, n) if (fabs(a[j][i]) > fabs(a[b][i])) b = j;
        if (i != b) swap(a[i], a[b]), res *= -1;
        res *= a[i][i];
        if (res == 0) return 0;
        FOR (j, i + 1, n) {
            db v = a[j][i] / a[i][i];
            if (v != 0) FOR (k, i + 1, n) a[j][k] -= v * a[i][k];
        }
    }
    return res;
}

// ======================================================================
// SolveLinear.h
// ======================================================================
/**
 * Author: Per Austrin, Simon Lindholm
 * Date: 2004-02-08
 * License: CC0
 * Description: Solves $A * x = b$. If there are multiple solutions, an arbitrary one is returned.
 *  Returns rank, or -1 if no solutions. Data in $A$ and $b$ is lost.
 * Usage: vd x(m); int r = solveLinear(A, b, x);
 * Time: O(n^2 m)
 * Status: tested on kattis:equationsolver, and bruteforce-tested mod 3 and 5 for n,m <= 3
 */

using vd = vt<db>;
const db eps = 1e-12; // absolute, tune to entries

int solveLinear(vt<vd>& A, vd& b, vd& x) {
    int n = size(A), m = size(x), rank = 0, br, bc;
    if (n) assert(size(A[0]) == m);
    vi col(m); iota(all(col), 0);

    F0R (i, n) {
        db v, bv = 0;
        FOR (r, i, n) FOR (c, i, m)
            if ((v = fabs(A[r][c])) > bv)
                br = r, bc = c, bv = v;
        if (bv <= eps) {
            FOR (j, i, n) if (fabs(b[j]) > eps) return -1;
            break;
        }
        swap(A[i], A[br]);
        swap(b[i], b[br]);
        swap(col[i], col[bc]);
        F0R (j, n) swap(A[j][i], A[j][bc]);
        bv = 1 / A[i][i];
        FOR (j, i + 1, n) {
            db fac = A[j][i] * bv;
            b[j] -= fac * b[i];
            FOR (k, i + 1, m) A[j][k] -= fac * A[i][k];
        }
        rank++;
    }

    x.assign(m, 0);
    for (int i = rank; i--;) {
        b[i] /= A[i][i];
        x[col[i]] = b[i];
        F0R (j, i) b[j] -= A[j][i] * b[i];
    }
    return rank; // (multiple solutions if rank < m)
}

// ======================================================================
// FastFourierTransform.h
// ======================================================================
/**
 * Author: Ludo Pulles, chilli, Simon Lindholm
 * Date: 2019-01-09
 * License: CC0
 * Source: http://neerc.ifmo.ru/trains/toulouse/2017/fft2.pdf (do read, it's excellent)
   Accuracy bound from http://www.daemonology.net/papers/fft.pdf
 * Description: fft(a) computes $\hat f(k) = \sum_x a[x] \exp(2\pi i \cdot k x / N)$ for all $k$. N must be a power of 2.
   Useful for convolution:
   \texttt{conv(a, b) = c}, where $c[x] = \sum a[i]b[x-i]$ (doubles: round with \texttt{llround}).
   For convolution of complex numbers or more than two vectors: FFT, multiply
   pointwise, divide by n, reverse(start+1, end), FFT back.
   Rounding is safe if $(\sum a_i^2 + \sum b_i^2)\log_2{N} < 9\cdot10^{14}$
   (in practice $10^{16}$; higher for random inputs).
   Otherwise, use NTT/FFTMod.
 * Time: O(N \log N) with $N = |A|+|B|$ ($\tilde 0.2s$ for $N=2^{20}$)
 * Status: somewhat tested
 * Details: An in-depth examination of precision for both FFT and FFTMod can be found
 * here (https://github.com/simonlindholm/fft-precision/blob/master/fft-precision.md)
 */

using C = complex<db>;
using vd = vt<db>;

void fft(vt<C> &a) {
    int n = size(a), L = 31 - __builtin_clz(n);
    static vt<complex<long double>> R(2, 1);
    static vt<C> rt(2, 1); // (^ 10% faster if db)
    for (static int k = 2; k < n; k *= 2) {
        R.resize(n); rt.resize(n);
        auto x = polar(1.0L, acos(-1.0L) / k);
        FOR (i, k, 2 * k) rt[i] = R[i] = i & 1 ? R[i / 2] * x : R[i / 2];
    } // <hash>
    vi rev(n);
    F0R (i, n) rev[i] = (rev[i / 2] | (i & 1) << L) / 2;
    F0R (i, n) if (i < rev[i]) swap(a[i], a[rev[i]]);
    for (int k = 1; k < n; k *= 2)
        for (int i = 0; i < n; i += 2 * k) F0R (j, k) {
			// C z = rt[j+k] * a[i+j+k]; // (25% faster if hand-rolled)  /// include-line
            auto x = (db *) & rt[j + k], y = (db *) & a[i + j + k]; /// exclude-line
            C z(x[0] * y[0] - x[1] * y[1], x[0] * y[1] + x[1] * y[0]); /// exclude-line
            a[i + j + k] = a[i + j] - z;
            a[i + j] += z;
        }
} // <hash>
vd conv(const vd &a, const vd &b) {
    if (a.empty() || b.empty()) return {};
    vd res(size(a) + size(b) - 1);
    int L = 32 - __builtin_clz(size(res)), n = 1 << L;
    vt<C> in(n), out(n);
    copy(all(a), begin(in));
    F0R (i, size(b)) in[i].imag(b[i]);
    fft(in);
    for (C& x : in) x *= x;
    F0R (i, n) out[i] = in[-i & (n - 1)] - conj(in[i]);
    fft(out);
    F0R (i, size(res)) res[i] = imag(out[i]) / (4 * n);
    return res;
}

// ======================================================================
// NumberTheoreticTransform.h
// ======================================================================
/**
 * Author: chilli
 * Date: 2019-04-16
 * License: CC0
 * Source: based on KACTL's FFT
 * Description: ntt(a) computes $\hat f(k) = \sum_x a[x] g^{xk}$ for all $k$, where $g=\text{root}^{(mod-1)/N}$.
 * N must be a power of 2.
 * Useful for convolution modulo specific nice primes of the form $2^a b+1$,
 * where the convolution result has size less than $2^a$. For arbitrary modulo, see FFTMod.
   \texttt{conv(a, b) = c}, where $c[x] = \sum a[i]b[x-i]$.
   For manual convolution: NTT the inputs, multiply
   pointwise, divide by n, reverse(start+1, end), NTT back.
 * Inputs must be in [0, mod).
 * Time: O(N \log N) with $N = |A|+|B|$ ($\tilde 0.2s$ for $N=2^{20}$)
 * Status: stress-tested
 */

#include "../number-theory/ModPow.h"

const ll root = 62; // mod = 998244353
// For p < 2^30 there is also e.g. 5 << 25, 7 << 26, 479 << 21
// and 483 << 21 (same root). The last two are > 10^9.

void ntt(vl &a) {
    int n = size(a), L = 31 - __builtin_clz(n);
    static vl rt(2, 1);
    for (static int k = 2, s = 2; k < n; k *= 2, s++) {
        rt.resize(n);
        ll z[] = {1, mpow(root, mod >> s)};
        FOR (i, k, 2 * k) rt[i] = rt[i / 2] * z[i & 1] % mod;
    } // <hash>
    vi rev(n);
    F0R (i, n) rev[i] = (rev[i / 2] | (i & 1) << L) / 2;
    F0R (i, n) if (i < rev[i]) swap(a[i], a[rev[i]]);
    for (int k = 1; k < n; k *= 2)
        for (int i = 0; i < n; i += 2 * k) F0R (j, k) {
            ll z = rt[j + k] * a[i + j + k] % mod, &ai = a[i + j];
            a[i + j + k] = ai - z + (z > ai ? mod : 0);
            ai += (ai + z >= mod ? z - mod : z);
        }
} // <hash>

vl conv(const vl &a, const vl &b) {
    if (a.empty() || b.empty()) return {};
    int s = size(a) + size(b) - 1, B = 32 - __builtin_clz(s);
    int n = 1 << B, inv = mpow(n, mod - 2);
    vl L(a), R(b), out(n);
    L.resize(n), R.resize(n);
    ntt(L), ntt(R);
    F0R (i, n) out[-i & (n - 1)] = L[i] * R[i] % mod * inv % mod;
    ntt(out);
    return {out.begin(), out.begin() + s};
}
