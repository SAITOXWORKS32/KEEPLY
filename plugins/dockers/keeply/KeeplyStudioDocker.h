/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#ifndef KEEPLY_STUDIO_DOCKER_H
#define KEEPLY_STUDIO_DOCKER_H

#include <QDockWidget>
#include <QIcon>
#include <QPointer>
#include <QSharedPointer>
#include <KoCanvasObserverBase.h>

class KoCanvasBase;
class QTabWidget;
class QToolButton;
class QSlider;
class QSpinBox;
class QDoubleSpinBox;
class QCheckBox;
class QComboBox;
class QLabel;
class QWidget;
class QVBoxLayout;
class KisCanvas2;
class KisAction;
class KisCurveWidget;
class KisSmoothingOptions;
class KeeplyMangaConfig;

/**
 * KEEPLY Studio docker: Clip Studio Paint inspired control surface for the
 * manga features. Every control is bound to KeeplyMangaConfig (persistent,
 * KConfigGroup "Keeply"), which is also what the stroke engine reads.
 */
class KeeplyStudioDocker : public QDockWidget, public KoCanvasObserverBase
{
    Q_OBJECT

public:
    enum IconId {
        IconMouseAssist, IconStabilizer, IconPressureCurve, IconStylus,
        IconGutter, IconFrameBorder, IconClipToFrame, IconPanelCut,
        IconDots, IconAngle, IconPatternShapes, IconLineExtract,
        IconMagnet, IconPerspectiveCube, IconFocusLines,
        IconBalloon, IconTextOrientation,
        IconMonochrome, IconTrimMarks, IconTouchKeyboard
    };

    KeeplyStudioDocker();
    ~KeeplyStudioDocker() override;

    QString observerName() override { return QStringLiteral("KeeplyStudioDocker"); }
    void setCanvas(KoCanvasBase *canvas) override;
    void unsetCanvas() override;

    /// Monochrome, vector-like icons painted in code (no external resources needed).
    static QIcon icon(IconId id, const QColor &color = QColor(0xDD, 0xDD, 0xDD));

    /// Dark Slate / Charcoal style sheet shared by the docker and the application.
    static QString applicationStyleSheet();

private Q_SLOTS:
    void slotConfigChanged();
    void slotApplyGuides();
    void slotStabilizerChanged(int value);
    void slotPressureCurveModified();
    void slotPresetChanged(int index);
    void slotResetDefaults();

private:
    QWidget *buildHeader();
    QWidget *buildPanelsTab();
    QWidget *buildToneTab();
    QWidget *buildRulersTab();
    QWidget *buildBalloonTab();
    QWidget *buildStrokeTab();
    QWidget *buildPageTab();

    QToolButton *makeToggle(IconId id, const QString &text, const QString &tooltip, bool checked);
    QWidget *makeRow(const QString &label, QWidget *field, IconId id);
    void syncUiFromConfig();
    void bindMouseAssistAction();

    KeeplyMangaConfig *m_cfg {nullptr};
    QPointer<KisCanvas2> m_canvas;
    bool m_updatingUi {false};

    QTabWidget *m_tabs {nullptr};

    // header
    QToolButton *m_assistButton {nullptr};
    QToolButton *m_snapButton {nullptr};
    QSlider *m_stabilizerQuick {nullptr};

    // A. panels
    QDoubleSpinBox *m_gutterMm {nullptr};
    QSpinBox *m_gutterPx {nullptr};
    QDoubleSpinBox *m_borderMm {nullptr};
    QCheckBox *m_borderOnBleed {nullptr};
    QCheckBox *m_clipToFrame {nullptr};
    QToolButton *m_borderColor {nullptr};

    // B. tones
    QSpinBox *m_lpi {nullptr};
    QSpinBox *m_toneAngle {nullptr};
    QComboBox *m_tonePattern {nullptr};
    QSlider *m_toneDensity {nullptr};
    QSlider *m_ltThreshold {nullptr};
    QDoubleSpinBox *m_ltThickness {nullptr};

    // C. rulers
    QComboBox *m_perspective {nullptr};
    QComboBox *m_focusType {nullptr};
    QSpinBox *m_focusDensity {nullptr};
    QDoubleSpinBox *m_focusWidth {nullptr};
    QSpinBox *m_focusLength {nullptr};
    QSpinBox *m_focusRandom {nullptr};

    // D. balloons
    QComboBox *m_balloonShape {nullptr};
    QDoubleSpinBox *m_balloonBorder {nullptr};
    QComboBox *m_textOrientation {nullptr};

    // E. stroke
    QCheckBox *m_rectify {nullptr};
    QCheckBox *m_velocityTaper {nullptr};
    QCheckBox *m_orthoLock {nullptr};
    QDoubleSpinBox *m_straightTol {nullptr};
    QSlider *m_curveStrength {nullptr};
    QSpinBox *m_taperLength {nullptr};
    QSlider *m_taperMin {nullptr};
    QSlider *m_speedThinning {nullptr};
    QSlider *m_stabilizer {nullptr};
    KisCurveWidget *m_curveWidget {nullptr};
    QComboBox *m_stylus1 {nullptr};
    QComboBox *m_stylus2 {nullptr};

    // F. page
    QComboBox *m_pagePreset {nullptr};
    QLabel *m_pageInfo {nullptr};
    QCheckBox *m_trimGuides {nullptr};
    QCheckBox *m_monochrome {nullptr};
    QCheckBox *m_touchBlock {nullptr};
    QCheckBox *m_darkTheme {nullptr};
    QCheckBox *m_mangaUi {nullptr};

    KisAction *m_assistAction {nullptr};
    KisAction *m_snapAction {nullptr};
    QSharedPointer<KisSmoothingOptions> m_smoothing;
};

#endif // KEEPLY_STUDIO_DOCKER_H
