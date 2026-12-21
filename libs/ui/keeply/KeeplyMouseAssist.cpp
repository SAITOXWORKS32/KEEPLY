/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeeplyMouseAssist.h"
#include "KeeplyMangaConfig.h"

#include <QtMath>
#include <algorithm>
#include <limits>

namespace {

inline qreal dot(const QPointF &a, const QPointF &b) { return a.x() * b.x() + a.y() * b.y(); }
inline qreal len(const QPointF &a) { return std::sqrt(dot(a, a)); }
inline qreal dist(const QPointF &a, const QPointF &b) { return len(a - b); }

inline QPointF normalized(const QPointF &v)
{
    const qreal l = len(v);
    return l > 1e-12 ? v / l : QPointF(0, 0);
}

/// Perpendicular distance from p to the infinite line through a-b.
qreal perpendicularDistance(const QPointF &p, const QPointF &a, const QPointF &b)
{
    const QPointF ab = b - a;
    const qreal l = len(ab);
    if (l < 1e-12) return dist(p, a);
    return std::abs((p.x() - a.x()) * ab.y() - (p.y() - a.y()) * ab.x()) / l;
}

// ---------------------------------------------------------------------
//  Schneider "An Algorithm for Automatically Fitting Digitized Curves"
// ---------------------------------------------------------------------

using Cubic = KeeplyMouseAssist::Cubic;

qreal B0(qreal u) { const qreal t = 1.0 - u; return t * t * t; }
qreal B1(qreal u) { const qreal t = 1.0 - u; return 3.0 * u * t * t; }
qreal B2(qreal u) { const qreal t = 1.0 - u; return 3.0 * u * u * t; }
qreal B3(qreal u) { return u * u * u; }

QVector<qreal> chordLengthParameterize(const QVector<QPointF> &d, int first, int last)
{
    QVector<qreal> u(last - first + 1);
    u[0] = 0.0;
    for (int i = first + 1; i <= last; ++i) {
        u[i - first] = u[i - first - 1] + dist(d[i], d[i - 1]);
    }
    const qreal total = u[last - first];
    if (total > 1e-12) {
        for (int i = 1; i <= last - first; ++i) u[i] /= total;
    }
    return u;
}

Cubic generateBezier(const QVector<QPointF> &d, int first, int last,
                     const QVector<qreal> &uPrime,
                     const QPointF &tHat1, const QPointF &tHat2)
{
    const int nPts = last - first + 1;
    qreal C[2][2] = {{0, 0}, {0, 0}};
    qreal X[2] = {0, 0};

    for (int i = 0; i < nPts; ++i) {
        const QPointF a1 = tHat1 * B1(uPrime[i]);
        const QPointF a2 = tHat2 * B2(uPrime[i]);

        C[0][0] += dot(a1, a1);
        C[0][1] += dot(a1, a2);
        C[1][1] += dot(a2, a2);

        const QPointF tmp = d[first + i]
            - (d[first] * (B0(uPrime[i]) + B1(uPrime[i]))
               + d[last] * (B2(uPrime[i]) + B3(uPrime[i])));
        X[0] += dot(a1, tmp);
        X[1] += dot(a2, tmp);
    }
    C[1][0] = C[0][1];

    const qreal detC0C1 = C[0][0] * C[1][1] - C[1][0] * C[0][1];
    const qreal detC0X = C[0][0] * X[1] - C[1][0] * X[0];
    const qreal detXC1 = X[0] * C[1][1] - X[1] * C[0][1];

    const qreal alphaL = std::abs(detC0C1) < 1e-12 ? 0.0 : detXC1 / detC0C1;
    const qreal alphaR = std::abs(detC0C1) < 1e-12 ? 0.0 : detC0X / detC0C1;

    const qreal segLength = dist(d[last], d[first]);
    const qreal epsilon = 1.0e-6 * segLength;

    Cubic bez;
    bez.p0 = d[first];
    bez.p3 = d[last];
    if (alphaL < epsilon || alphaR < epsilon) {
        // Wu/Barsky heuristic fallback
        const qreal dd = segLength / 3.0;
        bez.p1 = bez.p0 + tHat1 * dd;
        bez.p2 = bez.p3 + tHat2 * dd;
    } else {
        bez.p1 = bez.p0 + tHat1 * alphaL;
        bez.p2 = bez.p3 + tHat2 * alphaR;
    }
    return bez;
}

qreal newtonRaphsonRootFind(const Cubic &Q, const QPointF &P, qreal u)
{
    const QPointF q = Q.pointAt(u);

    // first derivative
    const QPointF q1 = Q.derivativeAt(u);

    // second derivative
    const QPointF c0 = (Q.p2 - Q.p1 * 2.0 + Q.p0) * 6.0;
    const QPointF c1 = (Q.p3 - Q.p2 * 2.0 + Q.p1) * 6.0;
    const QPointF q2 = c0 * (1.0 - u) + c1 * u;

    const qreal numerator = dot(q - P, q1);
    const qreal denominator = dot(q1, q1) + dot(q - P, q2);
    if (std::abs(denominator) < 1e-12) return u;
    return qBound(0.0, u - numerator / denominator, 1.0);
}

QVector<qreal> reparameterize(const QVector<QPointF> &d, int first, int last,
                              const QVector<qreal> &u, const Cubic &bez)
{
    QVector<qreal> out(last - first + 1);
    for (int i = first; i <= last; ++i) {
        out[i - first] = newtonRaphsonRootFind(bez, d[i], u[i - first]);
    }
    return out;
}

qreal computeMaxError(const QVector<QPointF> &d, int first, int last,
                      const Cubic &bez, const QVector<qreal> &u, int *splitPoint)
{
    *splitPoint = (last - first + 1) / 2 + first;
    qreal maxDist = 0.0;
    for (int i = first + 1; i < last; ++i) {
        const QPointF p = bez.pointAt(u[i - first]);
        const QPointF v = p - d[i];
        const qreal dd = dot(v, v);
        if (dd >= maxDist) {
            maxDist = dd;
            *splitPoint = i;
        }
    }
    return maxDist;
}

QPointF computeLeftTangent(const QVector<QPointF> &d, int end)
{
    // average over a few points to avoid noisy tangents
    QPointF t(0, 0);
    const int n = qMin(3, int(d.size()) - 1 - end);
    for (int k = 1; k <= n; ++k) t += normalized(d[end + k] - d[end]);
    return normalized(t);
}

QPointF computeRightTangent(const QVector<QPointF> &d, int end)
{
    QPointF t(0, 0);
    const int n = qMin(3, end);
    for (int k = 1; k <= n; ++k) t += normalized(d[end - k] - d[end]);
    return normalized(t);
}

QPointF computeCenterTangent(const QVector<QPointF> &d, int center)
{
    const QPointF v1 = d[center - 1] - d[center];
    const QPointF v2 = d[center] - d[center + 1];
    return normalized((v1 + v2) * 0.5);
}

void fitCubicRecursive(const QVector<QPointF> &d, int first, int last,
                       const QPointF &tHat1, const QPointF &tHat2,
                       qreal error, QVector<Cubic> &out, int depth)
{
    const int nPts = last - first + 1;

    if (nPts == 2) {
        const qreal dd = dist(d[last], d[first]) / 3.0;
        Cubic b;
        b.p0 = d[first];
        b.p3 = d[last];
        b.p1 = b.p0 + tHat1 * dd;
        b.p2 = b.p3 + tHat2 * dd;
        out.append(b);
        return;
    }

    QVector<qreal> u = chordLengthParameterize(d, first, last);
    Cubic bez = generateBezier(d, first, last, u, tHat1, tHat2);

    int splitPoint = 0;
    qreal maxError = computeMaxError(d, first, last, bez, u, &splitPoint);
    if (maxError < error) {
        out.append(bez);
        return;
    }

    const qreal iterationError = error * 4.0;
    if (maxError < iterationError) {
        for (int i = 0; i < 6; ++i) {
            const QVector<qreal> uPrime = reparameterize(d, first, last, u, bez);
            bez = generateBezier(d, first, last, uPrime, tHat1, tHat2);
            maxError = computeMaxError(d, first, last, bez, uPrime, &splitPoint);
            if (maxError < error) {
                out.append(bez);
                return;
            }
            u = uPrime;
        }
    }

    if (depth > 24 || splitPoint <= first || splitPoint >= last) {
        out.append(bez);
        return;
    }

    const QPointF tHatCenter = computeCenterTangent(d, splitPoint);
    fitCubicRecursive(d, first, splitPoint, tHat1, tHatCenter, error, out, depth + 1);
    fitCubicRecursive(d, splitPoint, last, tHatCenter * -1.0, tHat2, error, out, depth + 1);
}

} // namespace

// =====================================================================
//  Cubic
// =====================================================================

QPointF KeeplyMouseAssist::Cubic::pointAt(qreal t) const
{
    return p0 * B0(t) + p1 * B1(t) + p2 * B2(t) + p3 * B3(t);
}

QPointF KeeplyMouseAssist::Cubic::derivativeAt(qreal t) const
{
    const qreal s = 1.0 - t;
    return (p1 - p0) * (3.0 * s * s) + (p2 - p1) * (6.0 * s * t) + (p3 - p2) * (3.0 * t * t);
}

// =====================================================================
//  Setup
// =====================================================================

KeeplyMouseAssist::Params KeeplyMouseAssist::paramsFromConfig(const KeeplyMangaConfig *cfg)
{
    Params p;
    if (!cfg) return p;
    p.rectify = cfg->rectifyOnRelease();
    p.velocityTaper = cfg->velocityTaper();
    p.orthogonalLock = cfg->orthogonalLock();
    p.straightToleranceDeg = cfg->straightToleranceDeg();
    p.curveStrength = cfg->curveToleranceStrength();
    p.taperLengthPx = cfg->taperLengthPx();
    p.taperMinPressure = cfg->taperMinPressure();
    p.speedThinning = cfg->speedThinning();
    return p;
}

KeeplyMouseAssist::KeeplyMouseAssist()
{
}

KeeplyMouseAssist::KeeplyMouseAssist(const Params &params)
    : m_params(params)
{
}

void KeeplyMouseAssist::begin(const QPointF &pos, qint64 timeMs)
{
    m_samples.clear();
    m_samples.append({pos, timeMs});
    m_recording = true;
}

void KeeplyMouseAssist::addSample(const QPointF &pos, qint64 timeMs)
{
    if (!m_recording) return;
    if (!m_samples.isEmpty() && m_samples.last().pos == pos) return;
    m_samples.append({pos, timeMs});
}

void KeeplyMouseAssist::reset()
{
    m_samples.clear();
    m_recording = false;
}

// =====================================================================
//  Live helpers
// =====================================================================

qreal KeeplyMouseAssist::smoothstep(qreal x)
{
    x = qBound(0.0, x, 1.0);
    return x * x * (3.0 - 2.0 * x);
}

QPointF KeeplyMouseAssist::snapOrthogonal(const QPointF &pos, const QPointF &origin)
{
    const QPointF v = pos - origin;
    const qreal l = len(v);
    if (l < 1e-9) return pos;

    const qreal step = M_PI / 4.0;
    const qreal angle = std::atan2(v.y(), v.x());
    const qreal snapped = std::round(angle / step) * step;
    const QPointF dir(std::cos(snapped), std::sin(snapped));

    // Project instead of keeping |v|: the line follows the cursor smoothly
    // while sliding along the locked axis.
    return origin + dir * dot(v, dir);
}

qreal KeeplyMouseAssist::livePressure(qreal distanceFromStartPx, qreal normalizedSpeed) const
{
    qreal p = 1.0;
    if (m_params.velocityTaper) {
        const qreal tl = qMax<qreal>(1.0, m_params.taperLengthPx);
        const qreal ramp = smoothstep(distanceFromStartPx / tl);
        p = m_params.taperMinPressure + (1.0 - m_params.taperMinPressure) * ramp;
        p *= 1.0 - m_params.speedThinning * qBound(0.0, normalizedSpeed, 1.0);
    }
    return qBound<qreal>(m_params.taperMinPressure * 0.5, p, 1.0);
}

// =====================================================================
//  Basic polyline algorithms
// =====================================================================

QVector<QPointF> KeeplyMouseAssist::removeDuplicates(const QVector<QPointF> &pts, qreal minDist)
{
    QVector<QPointF> out;
    out.reserve(pts.size());
    for (const QPointF &p : pts) {
        if (out.isEmpty() || dist(out.last(), p) >= minDist) {
            out.append(p);
        }
    }
    // always keep the true last point
    if (pts.size() > 1 && out.last() != pts.last()) {
        if (out.size() > 1 && dist(out[out.size() - 2], pts.last()) < minDist) {
            out.last() = pts.last();
        } else {
            out.append(pts.last());
        }
    }
    return out;
}

QVector<int> KeeplyMouseAssist::simplifyRDPIndices(const QVector<QPointF> &pts, qreal epsilon)
{
    const int n = pts.size();
    if (n < 3) {
        QVector<int> all;
        for (int i = 0; i < n; ++i) all.append(i);
        return all;
    }

    QVector<bool> keep(n, false);
    keep[0] = keep[n - 1] = true;

    // iterative RDP (no recursion limit problems on very long strokes)
    QVector<QPair<int, int>> stack;
    stack.append({0, n - 1});
    while (!stack.isEmpty()) {
        const auto range = stack.takeLast();
        const int a = range.first, b = range.second;
        qreal maxD = 0.0;
        int idx = -1;
        for (int i = a + 1; i < b; ++i) {
            const qreal d = perpendicularDistance(pts[i], pts[a], pts[b]);
            if (d > maxD) { maxD = d; idx = i; }
        }
        if (idx >= 0 && maxD > epsilon) {
            keep[idx] = true;
            stack.append({a, idx});
            stack.append({idx, b});
        }
    }

    QVector<int> out;
    for (int i = 0; i < n; ++i) if (keep[i]) out.append(i);
    return out;
}

QVector<QPointF> KeeplyMouseAssist::simplifyRDP(const QVector<QPointF> &pts, qreal epsilon)
{
    QVector<QPointF> out;
    for (int i : simplifyRDPIndices(pts, epsilon)) out.append(pts[i]);
    return out;
}

QVector<QPointF> KeeplyMouseAssist::smoothPolyline(const QVector<QPointF> &pts, int passes)
{
    if (pts.size() < 3) return pts;
    QVector<QPointF> cur = pts;
    for (int pass = 0; pass < passes; ++pass) {
        QVector<QPointF> next = cur;
        for (int i = 1; i < cur.size() - 1; ++i) {
            next[i] = cur[i - 1] * 0.25 + cur[i] * 0.5 + cur[i + 1] * 0.25;
        }
        cur = next; // endpoints stay pinned
    }
    return cur;
}

qreal KeeplyMouseAssist::polylineLength(const QVector<QPointF> &pts)
{
    qreal l = 0.0;
    for (int i = 1; i < pts.size(); ++i) l += dist(pts[i], pts[i - 1]);
    return l;
}

qreal KeeplyMouseAssist::maxDeviationFromChord(const QVector<QPointF> &pts)
{
    if (pts.size() < 3) return 0.0;
    qreal m = 0.0;
    for (int i = 1; i < pts.size() - 1; ++i) {
        m = qMax(m, perpendicularDistance(pts[i], pts.first(), pts.last()));
    }
    return m;
}

QVector<KeeplyMouseAssist::Cubic> KeeplyMouseAssist::fitCubicSpline(const QVector<QPointF> &pts, qreal maxSquaredError)
{
    QVector<Cubic> out;
    if (pts.size() < 2) return out;
    const QPointF t1 = computeLeftTangent(pts, 0);
    const QPointF t2 = computeRightTangent(pts, pts.size() - 1);
    fitCubicRecursive(pts, 0, pts.size() - 1, t1, t2, maxSquaredError, out, 0);
    return out;
}

// =====================================================================
//  Analysis
// =====================================================================

bool KeeplyMouseAssist::isStraight(const QVector<QPointF> &pts, qreal pathLength) const
{
    if (pts.size() < 2) return false;
    const qreal chord = dist(pts.first(), pts.last());
    if (chord < m_params.minStrokeLengthPx) return false;

    // A looping / returning stroke is never a "failed straight line".
    if (pathLength / chord > 1.35) return false;

    const qreal tolRad = qDegreesToRadians(m_params.straightToleranceDeg);
    const qreal allowedDeviation = qMax<qreal>(2.0, chord * 0.5 * std::tan(tolRad));
    if (maxDeviationFromChord(pts) > allowedDeviation) return false;

    // Angular check: no sample may deviate from the chord direction by more
    // than a few times the tolerance once we are far enough from the start
    // (the very first pixels of a mouse stroke are always noisy).
    const QPointF dir = normalized(pts.last() - pts.first());
    const qreal ignoreRadius = qMin<qreal>(chord * 0.15, 20.0);
    for (const QPointF &p : pts) {
        const QPointF v = p - pts.first();
        const qreal l = len(v);
        if (l < ignoreRadius || l < 1e-9) continue;
        const qreal cosA = qBound(-1.0, dot(v / l, dir), 1.0);
        if (std::acos(cosA) > tolRad * 2.5) return false;
    }
    return true;
}

QVector<KeeplyMouseAssist::Cubic> KeeplyMouseAssist::fitWithCorners(const QVector<QPointF> &raw) const
{
    // 1. Remove stair-stepping: de-duplicate + light binomial smoothing.
    const qreal strength = qBound(0.0, m_params.curveStrength, 1.0);
    QVector<QPointF> pts = removeDuplicates(raw, 0.75);
    pts = smoothPolyline(pts, 1 + int(std::round(strength * 4.0)));
    if (pts.size() < 2) return {};

    // 2. RDP gives us the "skeleton"; vertices with a strong turning angle are corners.
    const qreal rdpEps = 1.5 + strength * 4.0;
    const QVector<int> skeleton = simplifyRDPIndices(pts, rdpEps);

    QVector<int> corners;
    corners.append(0);
    for (int k = 1; k + 1 < skeleton.size(); ++k) {
        const QPointF a = pts[skeleton[k - 1]];
        const QPointF b = pts[skeleton[k]];
        const QPointF c = pts[skeleton[k + 1]];
        // Ignore tiny segments: they come from noise, not from real corners.
        if (dist(a, b) < rdpEps * 4.0 || dist(b, c) < rdpEps * 4.0) continue;
        const QPointF v1 = normalized(b - a);
        const QPointF v2 = normalized(c - b);
        // angle between directions; sharp corner when directions differ a lot
        if (std::acos(qBound(-1.0, dot(v1, v2), 1.0)) > qDegreesToRadians(m_params.cornerAngleDeg)) {
            corners.append(skeleton[k]);
        }
    }
    corners.append(pts.size() - 1);

    // 3. Fit each corner-to-corner run independently with Schneider.
    const qreal tol = 1.0 + strength * 5.0;          // px
    const qreal maxSqErr = tol * tol;
    QVector<Cubic> segs;
    for (int i = 0; i + 1 < corners.size(); ++i) {
        const int a = corners[i], b = corners[i + 1];
        if (b - a < 1) continue;
        const QVector<QPointF> part = pts.mid(a, b - a + 1);
        segs += fitCubicSpline(part, maxSqErr);
    }
    return segs;
}

QVector<qreal> KeeplyMouseAssist::speedProfile(qreal totalLength) const
{
    // Returns normalized speed (0..1) sampled uniformly along the arc-length
    // of the *recorded* path, smoothed, to drive the velocity taper.
    Q_UNUSED(totalLength);
    const int n = m_samples.size();
    QVector<qreal> arc(n, 0.0), spd(n, 0.0);
    for (int i = 1; i < n; ++i) {
        const qreal d = dist(m_samples[i].pos, m_samples[i - 1].pos);
        const qreal dt = qMax<qint64>(1, m_samples[i].timeMs - m_samples[i - 1].timeMs) / 1000.0;
        arc[i] = arc[i - 1] + d;
        spd[i] = d / dt;
    }
    if (n > 1) spd[0] = spd[1];

    // Moving average, wide enough to hide timer jitter of mouse events.
    const int win = qMax(2, n / 12);
    QVector<qreal> sm(n, 0.0);
    for (int i = 0; i < n; ++i) {
        int c = 0; qreal s = 0.0;
        for (int k = qMax(0, i - win); k <= qMin(n - 1, i + win); ++k) { s += spd[k]; ++c; }
        sm[i] = c ? s / c : 0.0;
    }

    // resample at 64 uniform arc-length positions
    const int N = 64;
    QVector<qreal> out(N, 0.0);
    const qreal total = arc.isEmpty() ? 0.0 : arc.last();
    int j = 0;
    for (int i = 0; i < N; ++i) {
        const qreal s = total * i / qreal(N - 1);
        while (j + 1 < n - 1 && arc[j + 1] < s) ++j;
        const qreal span = (j + 1 < n) ? arc[j + 1] - arc[j] : 0.0;
        const qreal f = span > 1e-9 ? qBound(0.0, (s - arc[j]) / span, 1.0) : 0.0;
        const qreal v = (j + 1 < n) ? sm[j] * (1.0 - f) + sm[j + 1] * f : sm[j];
        out[i] = qBound(0.0, v / m_params.referenceSpeedPxPerSec, 1.0);
    }
    return out;
}

KeeplyMouseAssist::Result KeeplyMouseAssist::buildResult(ResultKind kind, const QVector<Cubic> &segs) const
{
    Result res;
    res.kind = kind;
    res.segments = segs;
    if (segs.isEmpty()) {
        res.kind = Unchanged;
        return res;
    }

    // 1. Flatten the spline into an (almost) uniformly spaced polyline.
    QVector<QPointF> poly;
    poly.append(segs.first().p0);
    for (const Cubic &c : segs) {
        const qreal approx = dist(c.p0, c.p1) + dist(c.p1, c.p2) + dist(c.p2, c.p3);
        const int steps = qMax(2, int(std::ceil(approx / 1.0)));
        for (int s = 1; s <= steps; ++s) {
            poly.append(c.pointAt(qreal(s) / steps));
        }
    }
    // thin the polyline so a 5000 px stroke does not create 5000 dabs of work
    QVector<QPointF> path = removeDuplicates(poly, 0.9);
    const qreal L = polylineLength(path);
    if (path.size() < 2 || L < 1e-6) {
        res.kind = Unchanged;
        return res;
    }

    // 2. Velocity profile of the original stroke, and time span.
    const QVector<qreal> speed = speedProfile(L);
    const qint64 t0 = m_samples.first().timeMs;
    const qint64 duration = qMax<qint64>(1, m_samples.last().timeMs - t0);

    // 3. Pressure per point: taper at both ends + speed thinning.
    qreal startSpeed = speed.first();
    qreal endSpeed = speed.last();
    const qreal baseTaper = qMax<qreal>(1.0, m_params.taperLengthPx);
    // A fast flick out of the stroke (high exit speed) gets a longer, pointier tail,
    // exactly like a G-pen flick.
    const qreal startTaper = qMin(baseTaper * (1.0 + 0.5 * startSpeed), L * 0.45);
    const qreal endTaper   = qMin(baseTaper * (1.0 + 1.0 * endSpeed),   L * 0.45);
    const qreal minP = m_params.taperMinPressure;

    res.path.reserve(path.size());
    qreal acc = 0.0;
    for (int i = 0; i < path.size(); ++i) {
        if (i > 0) acc += dist(path[i], path[i - 1]);

        qreal p = 1.0;
        if (m_params.velocityTaper) {
            const qreal rampIn  = smoothstep(acc / startTaper);
            const qreal rampOut = smoothstep((L - acc) / endTaper);
            p = minP + (1.0 - minP) * qMin(rampIn, rampOut);

            const qreal pos = (acc / L) * (speed.size() - 1);
            const int k = qBound(0, int(pos), speed.size() - 2);
            const qreal f = pos - k;
            const qreal v = speed[k] * (1.0 - f) + speed[k + 1] * f;
            p *= 1.0 - m_params.speedThinning * v;
        }

        PathPoint pp;
        pp.pos = path[i];
        pp.pressure = qBound<qreal>(minP * 0.5, p, 1.0);
        pp.timeMs = t0 + qint64(duration * (acc / L));
        res.path.append(pp);
    }
    return res;
}

KeeplyMouseAssist::Result KeeplyMouseAssist::finish() const
{
    Result none;
    if (!m_params.rectify || m_samples.size() < 2) return none;

    QVector<QPointF> pts;
    pts.reserve(m_samples.size());
    for (const Sample &s : m_samples) pts.append(s.pos);

    const qreal pathLength = polylineLength(pts);
    const qreal chord = dist(pts.first(), pts.last());
    if (pathLength < m_params.minStrokeLengthPx) return none;

    if (chord >= m_params.minStrokeLengthPx && isStraight(pts, pathLength)) {
        Cubic c;
        c.p0 = pts.first();
        c.p3 = pts.last();
        c.p1 = c.p0 + (c.p3 - c.p0) / 3.0;
        c.p2 = c.p0 + (c.p3 - c.p0) * (2.0 / 3.0);
        return buildResult(StraightLine, {c});
    }

    const QVector<Cubic> segs = fitWithCorners(pts);
    if (segs.isEmpty()) return none;
    return buildResult(SmoothCurve, segs);
}
