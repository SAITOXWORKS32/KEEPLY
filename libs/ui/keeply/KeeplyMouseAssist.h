/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef KEEPLY_MOUSE_ASSIST_H
#define KEEPLY_MOUSE_ASSIST_H

#include <QPointF>
#include <QVector>
#include <QtGlobal>
#include <kritaui_export.h>

class KeeplyMangaConfig;

/**
 * "Uso Manual" (Mouse Assist) engine.
 *
 * Pure geometry/maths, independent of the paint pipeline (only QtCore types),
 * so it can be unit-tested. All coordinates are image pixels.
 *
 * Pipeline:
 *   1. while drawing: record samples, optional Shift 0/45/90 deg lock,
 *      optional live pressure simulation (start taper + speed thinning);
 *   2. on release: detect straight line, or fit a smooth cubic Bezier spline
 *      (Ramer-Douglas-Peucker corner detection + Schneider least squares
 *      fitting), then re-sample it with a velocity based taper at both ends.
 */
class KRITAUI_EXPORT KeeplyMouseAssist
{
public:
    struct Sample {
        QPointF pos;
        qint64 timeMs {0};
    };

    struct PathPoint {
        QPointF pos;
        qreal pressure {1.0};
        qint64 timeMs {0};
    };

    struct Cubic {
        QPointF p0, p1, p2, p3;
        QPointF pointAt(qreal t) const;
        QPointF derivativeAt(qreal t) const;
    };

    enum ResultKind {
        Unchanged = 0,   ///< stroke too short / not worth touching
        StraightLine,
        SmoothCurve
    };

    struct Result {
        ResultKind kind {Unchanged};
        QVector<PathPoint> path;      ///< empty when kind == Unchanged
        QVector<Cubic> segments;      ///< fitted Bezier segments (for debugging / overlays)
    };

    struct Params {
        bool rectify {true};
        bool velocityTaper {true};
        bool orthogonalLock {true};
        qreal straightToleranceDeg {6.0};
        qreal curveStrength {0.5};       ///< 0 = hug the raw path, 1 = very smooth
        qreal taperLengthPx {60.0};
        qreal taperMinPressure {0.12};
        qreal speedThinning {0.45};
        qreal minStrokeLengthPx {10.0};
        qreal referenceSpeedPxPerSec {2500.0};   ///< speed that counts as "fast" (1.0)
        qreal cornerAngleDeg {55.0};             ///< turning angle that is kept as a sharp corner
    };

    static Params paramsFromConfig(const KeeplyMangaConfig *cfg);

    KeeplyMouseAssist();
    explicit KeeplyMouseAssist(const Params &params);

    void setParams(const Params &params) { m_params = params; }
    const Params &params() const { return m_params; }

    // ---- recording ----
    void begin(const QPointF &pos, qint64 timeMs);
    void addSample(const QPointF &pos, qint64 timeMs);
    void reset();
    bool isRecording() const { return m_recording; }
    const QVector<Sample> &samples() const { return m_samples; }

    // ---- analysis (call on mouse release) ----
    Result finish() const;

    // ---- live helpers ----
    /** Locks `pos` to the nearest 0/45/90/135... degree direction through `origin`. */
    static QPointF snapOrthogonal(const QPointF &pos, const QPointF &origin);

    /** Pressure simulated while the stroke is still being drawn. */
    qreal livePressure(qreal distanceFromStartPx, qreal normalizedSpeed) const;

    // ---- static algorithms (public for tests) ----
    static QVector<QPointF> removeDuplicates(const QVector<QPointF> &pts, qreal minDist = 0.5);
    static QVector<QPointF> simplifyRDP(const QVector<QPointF> &pts, qreal epsilon);
    static QVector<int> simplifyRDPIndices(const QVector<QPointF> &pts, qreal epsilon);
    static QVector<QPointF> smoothPolyline(const QVector<QPointF> &pts, int passes);
    static qreal polylineLength(const QVector<QPointF> &pts);
    static qreal maxDeviationFromChord(const QVector<QPointF> &pts);
    static QVector<Cubic> fitCubicSpline(const QVector<QPointF> &pts, qreal maxSquaredError);
    static qreal smoothstep(qreal x);

private:
    bool isStraight(const QVector<QPointF> &pts, qreal pathLength) const;
    QVector<Cubic> fitWithCorners(const QVector<QPointF> &pts) const;
    QVector<qreal> speedProfile(qreal totalLength) const;
    Result buildResult(ResultKind kind, const QVector<Cubic> &segs) const;

    Params m_params;
    QVector<Sample> m_samples;
    bool m_recording {false};
};

#endif // KEEPLY_MOUSE_ASSIST_H
