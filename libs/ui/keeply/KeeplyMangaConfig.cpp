/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeeplyMangaConfig.h"

#include <KSharedConfig>
#include <QtMath>

KeeplyMangaConfig::KeeplyMangaConfig()
{
    load();
}

KeeplyMangaConfig *KeeplyMangaConfig::instance()
{
    static KeeplyMangaConfig s_instance;
    return &s_instance;
}

KConfigGroup KeeplyMangaConfig::group()
{
    return KSharedConfig::openConfig()->group("Keeply");
}

void KeeplyMangaConfig::load()
{
    const KConfigGroup g = group();

#define LOAD(getter, member) member = g.readEntry(#getter, member)
    LOAD(panelGutterMm, m_panelGutterMm);
    LOAD(frameBorderMm, m_frameBorderMm);
    LOAD(frameBorderColor, m_frameBorderColor);
    LOAD(frameBorderOnBleed, m_frameBorderOnBleed);
    LOAD(autoClipToFrame, m_autoClipToFrame);
    LOAD(workingDpi, m_workingDpi);

    LOAD(toneLpi, m_toneLpi);
    LOAD(toneAngle, m_toneAngle);
    LOAD(tonePattern, m_tonePattern);
    LOAD(toneDensity, m_toneDensity);
    LOAD(lineExtractThreshold, m_lineExtractThreshold);
    LOAD(lineExtractThickness, m_lineExtractThickness);

    LOAD(snapToRuler, m_snapToRuler);
    LOAD(perspectiveType, m_perspectiveType);
    LOAD(focusLineType, m_focusLineType);
    LOAD(focusDensity, m_focusDensity);
    LOAD(focusLineWidth, m_focusLineWidth);
    LOAD(focusLengthPercent, m_focusLengthPercent);
    LOAD(focusRandomPercent, m_focusRandomPercent);

    LOAD(balloonShape, m_balloonShape);
    LOAD(balloonBorderPx, m_balloonBorderPx);
    LOAD(verticalText, m_verticalText);

    LOAD(mouseAssistEnabled, m_mouseAssistEnabled);
    LOAD(rectifyOnRelease, m_rectifyOnRelease);
    LOAD(velocityTaper, m_velocityTaper);
    LOAD(orthogonalLock, m_orthogonalLock);
    LOAD(straightToleranceDeg, m_straightToleranceDeg);
    LOAD(curveToleranceStrength, m_curveToleranceStrength);
    LOAD(taperLengthPx, m_taperLengthPx);
    LOAD(taperMinPressure, m_taperMinPressure);
    LOAD(speedThinning, m_speedThinning);
    LOAD(stabilizer, m_stabilizer);
    LOAD(pressureCurve, m_pressureCurve);
    LOAD(stylusButton1, m_stylusButton1);
    LOAD(stylusButton2, m_stylusButton2);

    LOAD(monochromeMode, m_monochromeMode);
    LOAD(canvasPreset, m_canvasPreset);
    LOAD(showTrimGuides, m_showTrimGuides);
    LOAD(blockFingerDrawing, m_blockFingerDrawing);
    LOAD(applyDarkTheme, m_applyDarkTheme);
    LOAD(mangaFocusedUi, m_mangaFocusedUi);
#undef LOAD

    // Defensive clamping: the config file can be edited by hand.
    m_workingDpi = qBound(72, m_workingDpi, 1200);
    m_toneLpi = qBound(5.0, m_toneLpi, 200.0);
    m_stabilizer = qBound(0, m_stabilizer, 100);
    m_straightToleranceDeg = qBound(0.5, m_straightToleranceDeg, 30.0);
    m_curveToleranceStrength = qBound(0.0, m_curveToleranceStrength, 1.0);
    m_taperMinPressure = qBound(0.01, m_taperMinPressure, 1.0);
    m_speedThinning = qBound(0.0, m_speedThinning, 1.0);
}

void KeeplyMangaConfig::save()
{
    KConfigGroup g = group();
#define SAVE(getter) g.writeEntry(#getter, getter())
    SAVE(panelGutterMm); SAVE(frameBorderMm); SAVE(frameBorderColor); SAVE(frameBorderOnBleed);
    SAVE(autoClipToFrame); SAVE(workingDpi);
    SAVE(toneLpi); SAVE(toneAngle); SAVE(tonePattern); SAVE(toneDensity);
    SAVE(lineExtractThreshold); SAVE(lineExtractThickness);
    SAVE(snapToRuler); SAVE(perspectiveType); SAVE(focusLineType); SAVE(focusDensity);
    SAVE(focusLineWidth); SAVE(focusLengthPercent); SAVE(focusRandomPercent);
    SAVE(balloonShape); SAVE(balloonBorderPx); SAVE(verticalText);
    SAVE(mouseAssistEnabled); SAVE(rectifyOnRelease); SAVE(velocityTaper); SAVE(orthogonalLock);
    SAVE(straightToleranceDeg); SAVE(curveToleranceStrength); SAVE(taperLengthPx);
    SAVE(taperMinPressure); SAVE(speedThinning); SAVE(stabilizer);
    SAVE(pressureCurve); SAVE(stylusButton1); SAVE(stylusButton2);
    SAVE(monochromeMode); SAVE(canvasPreset); SAVE(showTrimGuides);
    SAVE(blockFingerDrawing); SAVE(applyDarkTheme); SAVE(mangaFocusedUi);
#undef SAVE
    g.sync();
}

void KeeplyMangaConfig::resetToDefaults()
{
    KConfigGroup g = group();
    g.deleteGroup();
    g.sync();

    // Re-assign the compiled-in defaults by building a pristine instance
    // (its constructor calls load(), which now finds an empty group).
    KeeplyMangaConfig defaults;
    m_panelGutterMm = defaults.m_panelGutterMm;
    m_frameBorderMm = defaults.m_frameBorderMm;
    m_frameBorderColor = defaults.m_frameBorderColor;
    m_frameBorderOnBleed = defaults.m_frameBorderOnBleed;
    m_autoClipToFrame = defaults.m_autoClipToFrame;
    m_workingDpi = defaults.m_workingDpi;
    m_toneLpi = defaults.m_toneLpi;
    m_toneAngle = defaults.m_toneAngle;
    m_tonePattern = defaults.m_tonePattern;
    m_toneDensity = defaults.m_toneDensity;
    m_lineExtractThreshold = defaults.m_lineExtractThreshold;
    m_lineExtractThickness = defaults.m_lineExtractThickness;
    m_snapToRuler = defaults.m_snapToRuler;
    m_perspectiveType = defaults.m_perspectiveType;
    m_focusLineType = defaults.m_focusLineType;
    m_focusDensity = defaults.m_focusDensity;
    m_focusLineWidth = defaults.m_focusLineWidth;
    m_focusLengthPercent = defaults.m_focusLengthPercent;
    m_focusRandomPercent = defaults.m_focusRandomPercent;
    m_balloonShape = defaults.m_balloonShape;
    m_balloonBorderPx = defaults.m_balloonBorderPx;
    m_verticalText = defaults.m_verticalText;
    m_mouseAssistEnabled = defaults.m_mouseAssistEnabled;
    m_rectifyOnRelease = defaults.m_rectifyOnRelease;
    m_velocityTaper = defaults.m_velocityTaper;
    m_orthogonalLock = defaults.m_orthogonalLock;
    m_straightToleranceDeg = defaults.m_straightToleranceDeg;
    m_curveToleranceStrength = defaults.m_curveToleranceStrength;
    m_taperLengthPx = defaults.m_taperLengthPx;
    m_taperMinPressure = defaults.m_taperMinPressure;
    m_speedThinning = defaults.m_speedThinning;
    m_stabilizer = defaults.m_stabilizer;
    m_pressureCurve = defaults.m_pressureCurve;
    m_stylusButton1 = defaults.m_stylusButton1;
    m_stylusButton2 = defaults.m_stylusButton2;
    m_monochromeMode = defaults.m_monochromeMode;
    m_canvasPreset = defaults.m_canvasPreset;
    m_showTrimGuides = defaults.m_showTrimGuides;
    m_blockFingerDrawing = defaults.m_blockFingerDrawing;
    m_applyDarkTheme = defaults.m_applyDarkTheme;
    m_mangaFocusedUi = defaults.m_mangaFocusedUi;

    Q_EMIT changed();
}

int KeeplyMangaConfig::mmToPx(double mm, int dpi)
{
    return qRound(mm / 25.4 * dpi);
}

double KeeplyMangaConfig::pxToMm(double px, int dpi)
{
    return px / dpi * 25.4;
}

int KeeplyMangaConfig::gutterPx() const
{
    return mmToPx(m_panelGutterMm, m_workingDpi);
}

void KeeplyMangaConfig::setGutterPx(int px)
{
    setPanelGutterMm(pxToMm(px, m_workingDpi));
}

KeeplyMangaConfig::PagePreset KeeplyMangaConfig::pagePreset(int preset)
{
    // Standard Japanese manga manuscript paper: 3 mm bleed on each side.
    // B4 finished 257 x 364 mm, inner frame (kihon waku) 180 x 270 mm.
    // A4 finished 210 x 297 mm, inner frame 150 x 220 mm (typical doujin layout).
    PagePreset p;
    p.dpi = 600;
    p.bleedMm = 3.0;
    switch (preset) {
    case PresetA4_600:
        p.name = QStringLiteral("A4 (600 dpi)");
        p.finishedMm = QSizeF(210.0, 297.0);
        p.safeAreaMm = QSizeF(150.0, 220.0);
        break;
    case PresetB4_600:
    default:
        p.name = QStringLiteral("B4 (600 dpi)");
        p.finishedMm = QSizeF(257.0, 364.0);
        p.safeAreaMm = QSizeF(180.0, 270.0);
        break;
    }
    p.canvasMm = QSizeF(p.finishedMm.width() + 2 * p.bleedMm,
                        p.finishedMm.height() + 2 * p.bleedMm);
    return p;
}
