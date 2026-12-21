/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef KEEPLY_MANGA_CONFIG_H
#define KEEPLY_MANGA_CONFIG_H

#include <QObject>
#include <QColor>
#include <QString>
#include <QSizeF>
#include <kritaui_export.h>
#include <KConfigGroup>

/**
 * Central, persistent configuration of every KEEPLY manga feature.
 * Values are stored in the "Keeply" group of kritarc through KConfigGroup.
 * A process-wide singleton is used so the stroke engine (libs/ui), the
 * docker (plugins/dockers/keeply) and future tools see the same state.
 */
class KRITAUI_EXPORT KeeplyMangaConfig : public QObject
{
    Q_OBJECT

public:
    enum TonePattern { PatternDot = 0, PatternLine, PatternNoise, PatternCross };
    enum PerspectiveType { PerspectiveNone = 0, Perspective1Point, Perspective2Point, Perspective3Point, PerspectiveFisheye };
    enum FocusLineType { FocusRadial = 0, FocusParallel };
    enum BalloonShape { BalloonEllipse = 0, BalloonRect, BalloonThought, BalloonShout };
    enum CanvasPreset { PresetCustom = 0, PresetB4_600, PresetA4_600 };

    static KeeplyMangaConfig *instance();

    void load();
    void save();
    void resetToDefaults();

    // ---- Page presets (B4 / A4 @ 600 DPI, Japanese manga standard) ----
    struct PagePreset {
        QString name;
        int dpi;
        QSizeF finishedMm;   // trim size (tomburi / finished frame)
        QSizeF canvasMm;     // finished + bleed on every side
        QSizeF safeAreaMm;   // inner frame / text safe area
        double bleedMm;
    };
    static PagePreset pagePreset(int preset);
    static int mmToPx(double mm, int dpi);
    static double pxToMm(double px, int dpi);

    // Gutter helpers (mm <-> px at the configured working DPI)
    int gutterPx() const;
    void setGutterPx(int px);

#define KEEPLY_PROP(Type, getter, Setter, member, defaultValue) \
    public: \
        Type getter() const { return member; } \
        void Setter(const Type &v) { if (member == v) return; member = v; writeEntry(#getter, v); Q_EMIT changed(); } \
    private: \
        Type member = defaultValue;

    // A. Panels & layout
    KEEPLY_PROP(double, panelGutterMm,      setPanelGutterMm,      m_panelGutterMm,      5.0)
    KEEPLY_PROP(double, frameBorderMm,      setFrameBorderMm,      m_frameBorderMm,      0.5)
    KEEPLY_PROP(QColor, frameBorderColor,   setFrameBorderColor,   m_frameBorderColor,   QColor(Qt::black))
    KEEPLY_PROP(bool,   frameBorderOnBleed, setFrameBorderOnBleed, m_frameBorderOnBleed, false)
    KEEPLY_PROP(bool,   autoClipToFrame,    setAutoClipToFrame,    m_autoClipToFrame,    true)
    KEEPLY_PROP(int,    workingDpi,         setWorkingDpi,         m_workingDpi,         600)

    // B. Screentones
    KEEPLY_PROP(double, toneLpi,            setToneLpi,            m_toneLpi,            60.0)
    KEEPLY_PROP(double, toneAngle,          setToneAngle,          m_toneAngle,          45.0)
    KEEPLY_PROP(int,    tonePattern,        setTonePattern,        m_tonePattern,        int(PatternDot))
    KEEPLY_PROP(double, toneDensity,        setToneDensity,        m_toneDensity,        0.5)
    KEEPLY_PROP(int,    lineExtractThreshold, setLineExtractThreshold, m_lineExtractThreshold, 128)
    KEEPLY_PROP(double, lineExtractThickness, setLineExtractThickness, m_lineExtractThickness, 1.5)

    // C. Rulers & perspective
    KEEPLY_PROP(bool,   snapToRuler,        setSnapToRuler,        m_snapToRuler,        false)
    KEEPLY_PROP(int,    perspectiveType,    setPerspectiveType,    m_perspectiveType,    int(PerspectiveNone))
    KEEPLY_PROP(int,    focusLineType,      setFocusLineType,      m_focusLineType,      int(FocusRadial))
    KEEPLY_PROP(int,    focusDensity,       setFocusDensity,       m_focusDensity,       120)
    KEEPLY_PROP(double, focusLineWidth,     setFocusLineWidth,     m_focusLineWidth,     2.0)
    KEEPLY_PROP(int,    focusLengthPercent, setFocusLengthPercent, m_focusLengthPercent, 60)
    KEEPLY_PROP(int,    focusRandomPercent, setFocusRandomPercent, m_focusRandomPercent, 25)

    // D. Balloons & text
    KEEPLY_PROP(int,    balloonShape,       setBalloonShape,       m_balloonShape,       int(BalloonEllipse))
    KEEPLY_PROP(double, balloonBorderPx,    setBalloonBorderPx,    m_balloonBorderPx,    6.0)
    KEEPLY_PROP(bool,   verticalText,       setVerticalText,       m_verticalText,       false)

    // E. Stroke / mouse / tablet
    KEEPLY_PROP(bool,   mouseAssistEnabled, setMouseAssistEnabled, m_mouseAssistEnabled, false)
    KEEPLY_PROP(bool,   rectifyOnRelease,   setRectifyOnRelease,   m_rectifyOnRelease,   true)
    KEEPLY_PROP(bool,   velocityTaper,      setVelocityTaper,      m_velocityTaper,      true)
    KEEPLY_PROP(bool,   orthogonalLock,     setOrthogonalLock,     m_orthogonalLock,     true)
    KEEPLY_PROP(double, straightToleranceDeg, setStraightToleranceDeg, m_straightToleranceDeg, 6.0)
    KEEPLY_PROP(double, curveToleranceStrength, setCurveToleranceStrength, m_curveToleranceStrength, 0.5)
    KEEPLY_PROP(double, taperLengthPx,      setTaperLengthPx,      m_taperLengthPx,      60.0)
    KEEPLY_PROP(double, taperMinPressure,   setTaperMinPressure,   m_taperMinPressure,   0.12)
    KEEPLY_PROP(double, speedThinning,      setSpeedThinning,      m_speedThinning,      0.45)
    KEEPLY_PROP(int,    stabilizer,         setStabilizer,         m_stabilizer,         0)
    KEEPLY_PROP(QString, pressureCurve,     setPressureCurve,      m_pressureCurve,      QStringLiteral("0,0;1,1;"))
    KEEPLY_PROP(QString, stylusButton1,     setStylusButton1,      m_stylusButton1,      QStringLiteral("eraser"))
    KEEPLY_PROP(QString, stylusButton2,     setStylusButton2,      m_stylusButton2,      QStringLiteral("eyedropper"))

    // F. Canvas & system
    KEEPLY_PROP(bool,   monochromeMode,     setMonochromeMode,     m_monochromeMode,     false)
    KEEPLY_PROP(int,    canvasPreset,       setCanvasPreset,       m_canvasPreset,       int(PresetB4_600))
    KEEPLY_PROP(bool,   showTrimGuides,     setShowTrimGuides,     m_showTrimGuides,     true)
    KEEPLY_PROP(bool,   blockFingerDrawing, setBlockFingerDrawing, m_blockFingerDrawing, true)
    KEEPLY_PROP(bool,   applyDarkTheme,     setApplyDarkTheme,     m_applyDarkTheme,     true)
    KEEPLY_PROP(bool,   mangaFocusedUi,     setMangaFocusedUi,     m_mangaFocusedUi,     true)

#undef KEEPLY_PROP

Q_SIGNALS:
    void changed();

private:
    KeeplyMangaConfig();

    template<typename T>
    void writeEntry(const char *key, const T &value)
    {
        KConfigGroup g = group();
        g.writeEntry(key, value);
        g.sync();
    }
    static KConfigGroup group();
};

#endif // KEEPLY_MANGA_CONFIG_H
