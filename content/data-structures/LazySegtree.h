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
#pragma once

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