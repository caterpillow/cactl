// ======================================================================
// Point.h
// ======================================================================
/**
 * Author: caterpillow
 * Date: 2025-08-24
 * License: CC0
 * Source: modified the original kactl 
 * Description: Class to handle points in the plane.
 * 	T can be e.g. double or long long. (Avoid int.)
 * 	unit, normal, rotate need T = double.
 *  This struct does not implement a custom comma operator. 
 * Status: there's no way this is broken
 */

template <class T> int sgn(T x) { return (x > 0) - (x < 0); }
template<class T>
struct Point {
    using P = Point<T>;
    T x = 0, y = 0;
    #define op1(o) P operator o (P p) const { return {x o p.x, y o p.y}; }
    op1(+) op1(-)
    #define op2(o) P operator o (T z) const { return {x o z, y o z}; }
    op2(*) op2(/)
    T dot(P p) const { return x * p.x + y * p.y; }
    T cross(P p) const { return x * p.y - y * p.x; }
    #define op3(o) T o (P a, P b) const { return (a - *this). o (b - *this); }
    op3(dot) op3(cross)
    #define op4(o) bool operator o (P p) const { return tie(x, y) o tie(p.x, p.y); }
    op4(<) op4(==) op4(!=)
    int half() const { return y < 0 || (y == 0 && x < 0); }
    // radial
    // bool operator<(P p) const {
    //     return make_pair(half(), (T) 0) < make_pair(p.half(), cross(p));
    // }
    T dist2() const { return x * x + y * y; }
    db dist() const { return sqrtl((db) dist2()); }
    // angle to x-axis in interval [-pi, pi]
    db angle() const { return atan2l(y, x); }
    P unit() const { return *this / dist(); }
    P perp() const { return {-y, x}; } // rotate 90 degrees left
    P normal() const { return perp().unit(); }
    // ccw by a radians about origin
    P rotate(db a) const {
        return P{x * cos(a) - y * sin(a), x * sin(a) + y * cos(a)};
    }
    // angle at *this between a and b, in [-pi, pi]
    db angle(P a, P b) const {
        return atan2l((db) cross(a, b), (db) dot(a, b));
    }
    friend ostream& operator<<(ostream& os, P p) {
        return os << "(" << p.x << ", " << p.y << ") ";
    }
};

// ======================================================================
// SegmentIntersection.h
// ======================================================================
/**
 * Author: Victor Lecomte, chilli
 * Date: 2019-04-27
 * License: CC0
 * Source: https://vlecomte.github.io/cp-geo.pdf
 * Description:\\
\begin{minipage}{75mm}
If a unique intersection point between the line segments going from s1 to e1 and from s2 to e2 exists then it is returned.
If no intersection point exists an empty vector is returned.
If infinitely many exist a vector with 2 elements is returned, containing the endpoints of the common line segment.
The wrong position will be returned if P is Point<ll> and the intersection point does not have integer coordinates.
Intermediate products of three coordinates need |coord| <= 500 for int, 5e5 for ll.
\end{minipage}
\begin{minipage}{15mm}
\includegraphics[width=\textwidth]{content/geometry/SegmentIntersection}
\end{minipage}
 * Usage:
 * vt<P> inter = seg_inter(s1,e1,s2,e2);
 * if (size(inter) == 1)
 *   cout << "segments intersect at " << inter[0] << endl;
 * Status: stress-tested, tested on kattis:intersection
 */

#include "Point.h"
#include "OnSegment.h"

template<class P> vt<P> seg_inter(P a, P b, P c, P d) {
    auto oa = c.cross(d, a), ob = c.cross(d, b),
         oc = a.cross(b, c), od = a.cross(b, d);
    // Checks if intersection is single non-endpoint point.
    if (sgn(oa) * sgn(ob) < 0 && sgn(oc) * sgn(od) < 0)
        return {(a * ob - b * oa) / (ob - oa)};
    set<P> s;
    if (on_segment(c, d, a)) s.insert(a);
    if (on_segment(c, d, b)) s.insert(b);
    if (on_segment(a, b, c)) s.insert(c);
    if (on_segment(a, b, d)) s.insert(d);
    return {all(s)};
}

// ======================================================================
// lineIntersection.h
// ======================================================================
/**
 * Author: Victor Lecomte, chilli
 * Date: 2019-05-05
 * License: CC0
 * Source: https://vlecomte.github.io/cp-geo.pdf
 * Description:\\
\begin{minipage}{75mm}
If a unique intersection point of the lines going through s1,e1 and s2,e2 (s1!=e1, s2!=e2) exists \{1, point\} is returned.
If no intersection point exists \{0, (0,0)\} is returned and if infinitely many exists \{-1, (0,0)\} is returned.
The wrong position will be returned if P is Point<ll> and the intersection point does not have integer coordinates.
Intermediate products of three coordinates need |coord| <= 500 for int, 5e5 for ll.
\end{minipage}
\begin{minipage}{15mm}
\includegraphics[width=\textwidth]{content/geometry/lineIntersection}
\end{minipage}
 * Usage:
 * 	auto res = line_inter(s1,e1,s2,e2);
 * 	if (res.first == 1)
 * 		cout << "intersection point at " << res.second << endl;
 * Status: stress-tested, and tested through half-plane tests
 */

#include "Point.h"

template<class P>
pair<int, P> line_inter(P s1, P e1, P s2, P e2) {
    auto d = (e1 - s1).cross(e2 - s2);
    if (d == 0) // if parallel
        return {-(s1.cross(e1, s2) == 0), P{}};
    auto p = s2.cross(e1, e2), q = s2.cross(e2, s1);
    return {1, (s1 * p + e1 * q) / d};
}

// ======================================================================
// sideOf.h
// ======================================================================
/**
 * Author: Ulf Lundstrom
 * Date: 2009-03-21
 * License: CC0
 * Source:
 * Description: Returns where $p$ is as seen from $s$ towards $e$. 1/0/-1 $\Leftrightarrow$ left/on line/right.
 * If the optional argument $eps$ is given 0 is returned if $p$ is within distance $eps$ from the line.
 * P is supposed to be Point<T> where T is e.g. double or long long.
 * It uses products in intermediate steps so watch out for overflow if using int or long long.
 * Usage:
 * 	bool left = side_of(p1,p2,q)==1;
 * Status: tested
 */

#include "Point.h"

template<class P>
int side_of(P s, P e, P p) { return sgn(s.cross(e, p)); }

template<class P>
int side_of(const P& s, const P& e, const P& p, db eps) {
    auto a = (e - s).cross(p - s);
    db l = (e - s).dist() * eps;
    return (a > l) - (a < -l);
}

// ======================================================================
// OnSegment.h
// ======================================================================
/**
 * Author: Victor Lecomte, chilli
 * Date: 2019-04-26
 * License: CC0
 * Source: https://vlecomte.github.io/cp-geo.pdf
 * Description: Returns true iff p lies on the line segment from s to e, endpoints included.
 * Use \texttt{(seg\_dist(s,e,p) < epsilon)} instead when using Point<double>.
 * Status:
 */

#include "Point.h"

template<class P> bool on_segment(P s, P e, P p) {
    return p.cross(s, e) == 0 && (s - p).dot(e - p) <= 0;
}

// ======================================================================
// InsidePolygon.h
// ======================================================================
/**
 * Author: Victor Lecomte, chilli
 * Date: 2019-04-26
 * License: CC0
 * Source: https://vlecomte.github.io/cp-geo.pdf
 * Description: Returns true if p lies within the polygon. If strict is true,
 * it returns false for points on the boundary. Exact for ll with
 * $|coord| \le 10^9$.
 * Time: O(n)
 * Usage:
 * vt<P> v = {P{4,4}, P{1,2}, P{2,1}};
 * bool in = in_polygon(v, P{3, 3}, false);
 * Status: stress-tested and tested on kattis:pointinpolygon
 */

#include "Point.h"
#include "OnSegment.h"

template<class P>
bool in_polygon(vt<P> &p, P a, bool strict = true) {
    int cnt = 0, n = size(p);
    F0R (i, n) {
        P q = p[(i + 1) % n];
        if (on_segment(p[i], q, a)) return !strict;
		//or: if (seg_dist(p[i], q, a) <= eps) return !strict;
        cnt ^= ((a.y < p[i].y) - (a.y < q.y)) * a.cross(p[i], q) > 0;
    }
    return cnt;
}

// ======================================================================
// PolygonArea.h
// ======================================================================
/**
 * Author: Ulf Lundstrom
 * Date: 2009-03-21
 * License: CC0
 * Source: tinyKACTL
 * Description: Returns twice the signed area of a polygon.
 *  Clockwise enumeration gives negative area. Watch out for overflow if using int as T!
 * Status: Stress-tested and tested on kattis:polygonarea
 */

#include "Point.h"

template<class T>
T polygon_area(const vt<Point<T>>& v) {
    T a = v.back().cross(v[0]);
    F0R (i, size(v) - 1) a += v[i].cross(v[i + 1]);
    return a;
}

// ======================================================================
// ConvexHull.h
// ======================================================================
/**
 * Author: Stjepan Glavina, chilli
 * Date: 2019-05-05
 * License: Unlicense
 * Source: https://github.com/stjepang/snippets/blob/master/convex_hull.cpp
 * Description:
\\\begin{minipage}{75mm}
Returns a vector of the points of the convex hull in counter-clockwise order.
Points on the edge of the hull between two other points are not considered part of the hull.
\end{minipage}
\begin{minipage}{15mm}
\vspace{-6mm}
\includegraphics[width=\textwidth]{content/geometry/ConvexHull}
\vspace{-6mm}
\end{minipage}
 * Time: O(n \log n)
 * Status: stress-tested, tested with kattis:convexhull
*/

#include "Point.h"

vt<P> convex_hull(vt<P> pts) {
    if (size(pts) <= 1) return pts;
    sort(all(pts)); // lex sort
    vt<P> h(size(pts) + 1);
    int s = 0, t = 0;
    for (int it = 2; it--; s = --t, reverse(all(pts)))
        for (P p : pts) {
            while (t >= s + 2 && h[t - 2].cross(h[t - 1], p) <= 0) t--;
            h[t++] = p;
        }
    return {h.begin(), h.begin() + t - (t == 2 && h[0] == h[1])};
}
