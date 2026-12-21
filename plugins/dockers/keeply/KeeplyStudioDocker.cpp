/*
 *  SPDX-FileCopyrightText: 2026 KEEPLY contributors
 *  SPDX-License-Identifier: GPL-3.0-or-later
 */

#include "KeeplyStudioDocker.h"

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QFrame>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QSlider>
#include <QSpinBox>
#include <QTabWidget>
#include <QToolButton>
#include <QVBoxLayout>
#include <QtMath>

#include <klocalizedstring.h>

#include <kis_action.h>
#include <kis_action_manager.h>
#include <kis_canvas2.h>
#include <kis_config.h>
#include <kis_coordinates_converter.h>
#include <kis_cubic_curve.h>
#include <kis_curve_widget.h>
#include <kis_guides_config.h>
#include <kis_guides_manager.h>
#include <kis_image.h>
#include <kis_smoothing_options.h>
#include <KisDocument.h>
#include <KisViewManager.h>

#include "KeeplyMangaConfig.h"

// =====================================================================
//  Icons (monochrome, painted with QPainter so no resource files needed)
// =====================================================================

QIcon KeeplyStudioDocker::icon(IconId id, const QColor &color)
{
    const int S = 64;
    QPixmap pm(S, S);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);

    QPen pen(color, 4.0, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);

    switch (id) {
    case IconMouseAssist: {
        // mouse body
        p.drawRoundedRect(QRectF(10, 6, 24, 38), 11, 11);
        p.drawLine(QPointF(22, 6), QPointF(22, 20));
        p.drawLine(QPointF(10, 20), QPointF(34, 20));
        // wobbly line becoming a clean tapered curve
        QPainterPath wob;
        wob.moveTo(34, 58);
        wob.cubicTo(40, 48, 44, 62, 50, 52);
        wob.cubicTo(54, 46, 58, 54, 60, 46);
        p.setPen(QPen(color, 2.5, Qt::DotLine, Qt::RoundCap));
        p.drawPath(wob);
        p.setPen(pen);
        QPainterPath clean;
        clean.moveTo(30, 60);
        clean.quadTo(46, 40, 61, 44);
        p.drawPath(clean);
        break;
    }
    case IconStabilizer: {
        QPainterPath wave;
        wave.moveTo(6, 40);
        wave.cubicTo(12, 20, 18, 52, 24, 32);
        p.setPen(QPen(color, 3.0, Qt::DotLine, Qt::RoundCap));
        p.drawPath(wave);
        p.setPen(pen);
        p.drawLine(QPointF(26, 32), QPointF(58, 32));
        p.drawLine(QPointF(50, 25), QPointF(58, 32));
        p.drawLine(QPointF(50, 39), QPointF(58, 32));
        break;
    }
    case IconPressureCurve: {
        p.drawLine(QPointF(10, 6), QPointF(10, 56));
        p.drawLine(QPointF(10, 56), QPointF(58, 56));
        QPainterPath c;
        c.moveTo(10, 56);
        c.cubicTo(30, 54, 36, 14, 58, 10);
        p.drawPath(c);
        p.setBrush(color);
        p.drawEllipse(QPointF(46, 22), 4, 4); // stylus tip on the curve
        break;
    }
    case IconStylus: {
        QPainterPath pen2;
        pen2.moveTo(14, 54);
        pen2.lineTo(18, 42);
        pen2.lineTo(46, 12);
        pen2.lineTo(54, 20);
        pen2.lineTo(26, 50);
        pen2.closeSubpath();
        p.drawPath(pen2);
        p.setBrush(color);
        p.drawEllipse(QPointF(37, 28), 3, 3);
        p.drawEllipse(QPointF(30, 36), 3, 3);
        break;
    }
    case IconGutter: {
        p.drawRect(QRectF(6, 16, 20, 32));
        p.drawRect(QRectF(38, 16, 20, 32));
        p.drawLine(QPointF(27, 32), QPointF(37, 32));
        p.drawLine(QPointF(27, 32), QPointF(31, 28));
        p.drawLine(QPointF(27, 32), QPointF(31, 36));
        p.drawLine(QPointF(37, 32), QPointF(33, 28));
        p.drawLine(QPointF(37, 32), QPointF(33, 36));
        break;
    }
    case IconFrameBorder:
        p.setPen(QPen(color, 9.0, Qt::SolidLine, Qt::SquareCap, Qt::MiterJoin));
        p.drawRect(QRectF(12, 12, 40, 40));
        break;
    case IconClipToFrame: {
        p.drawRect(QRectF(8, 8, 48, 48));
        p.drawLine(QPointF(58, 58), QPointF(32, 32));
        p.drawLine(QPointF(32, 32), QPointF(32, 44));
        p.drawLine(QPointF(32, 32), QPointF(44, 32));
        break;
    }
    case IconPanelCut: {
        p.drawRect(QRectF(8, 8, 48, 48));
        p.setPen(QPen(color, 3.0, Qt::DashLine, Qt::RoundCap));
        p.drawLine(QPointF(4, 46), QPointF(60, 20));
        break;
    }
    case IconDots: {
        p.setBrush(color);
        p.setPen(Qt::NoPen);
        for (int r = 0; r < 4; ++r)
            for (int c = 0; c < 4; ++c)
                p.drawEllipse(QPointF(10 + c * 15 + (r % 2 ? 7 : 0), 10 + r * 15), 4.0, 4.0);
        break;
    }
    case IconAngle: {
        p.drawArc(QRectF(8, 8, 48, 48), 0, 16 * 180);
        p.drawLine(QPointF(8, 32), QPointF(56, 32));
        p.drawLine(QPointF(32, 32), QPointF(32 + 22 * std::cos(M_PI / 4), 32 - 22 * std::sin(M_PI / 4)));
        break;
    }
    case IconPatternShapes: {
        p.drawEllipse(QPointF(16, 18), 9, 9);
        p.drawLine(QPointF(34, 10), QPointF(58, 26));
        p.drawLine(QPointF(34, 22), QPointF(58, 38));
        p.drawLine(QPointF(10, 44), QPointF(26, 58));
        p.drawLine(QPointF(26, 44), QPointF(10, 58));
        p.drawLine(QPointF(40, 42), QPointF(56, 58));
        p.drawLine(QPointF(56, 42), QPointF(40, 58));
        break;
    }
    case IconLineExtract: {
        p.drawRect(QRectF(6, 10, 52, 44));
        p.drawLine(QPointF(32, 10), QPointF(32, 54));
        p.setBrush(color);
        p.drawRect(QRectF(6, 34, 26, 20));           // "photo" half: solid
        p.setBrush(Qt::NoBrush);
        QPainterPath mt;                              // "line art" half: outline mountain
        mt.moveTo(34, 52);
        mt.lineTo(43, 28);
        mt.lineTo(50, 40);
        mt.lineTo(56, 32);
        p.drawPath(mt);
        break;
    }
    case IconMagnet: {
        QPainterPath m;
        m.moveTo(14, 8);
        m.lineTo(14, 36);
        m.arcTo(QRectF(14, 22, 36, 34), 180, 180);
        m.lineTo(50, 8);
        p.setPen(QPen(color, 9.0, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin));
        p.drawPath(m);
        break;
    }
    case IconPerspectiveCube: {
        p.drawRect(QRectF(10, 22, 30, 30));
        p.drawRect(QRectF(24, 8, 30, 30));
        p.drawLine(QPointF(10, 22), QPointF(24, 8));
        p.drawLine(QPointF(40, 22), QPointF(54, 8));
        p.drawLine(QPointF(10, 52), QPointF(24, 38));
        p.drawLine(QPointF(40, 52), QPointF(54, 38));
        break;
    }
    case IconFocusLines: {
        p.setPen(QPen(color, 3.0, Qt::SolidLine, Qt::RoundCap));
        p.drawEllipse(QPointF(32, 32), 7, 7);
        for (int i = 0; i < 12; ++i) {
            const qreal a = i * M_PI / 6.0;
            p.drawLine(QPointF(32 + 14 * std::cos(a), 32 + 14 * std::sin(a)),
                       QPointF(32 + 28 * std::cos(a), 32 + 28 * std::sin(a)));
        }
        break;
    }
    case IconBalloon: {
        QPainterPath b;
        b.addEllipse(QRectF(6, 8, 52, 36));
        QPainterPath tail;
        tail.moveTo(20, 40);
        tail.lineTo(14, 58);
        tail.lineTo(32, 44);
        p.drawPath(b);
        p.drawPath(tail);
        break;
    }
    case IconTextOrientation: {
        QFont f;
        f.setBold(true);
        f.setPixelSize(34);
        p.setFont(f);
        p.drawText(QRectF(4, 6, 36, 40), Qt::AlignCenter, QStringLiteral("A"));
        p.drawLine(QPointF(52, 8), QPointF(52, 52));       // vertical arrow
        p.drawLine(QPointF(52, 52), QPointF(46, 44));
        p.drawLine(QPointF(52, 52), QPointF(58, 44));
        p.drawLine(QPointF(6, 56), QPointF(40, 56));       // horizontal arrow
        p.drawLine(QPointF(40, 56), QPointF(32, 50));
        p.drawLine(QPointF(40, 56), QPointF(32, 62));
        break;
    }
    case IconMonochrome: {
        p.drawEllipse(QRectF(8, 8, 48, 48));
        QPainterPath half;
        half.moveTo(32, 8);
        half.arcTo(QRectF(8, 8, 48, 48), 90, 180);
        half.closeSubpath();
        p.setBrush(color);
        p.drawPath(half);
        break;
    }
    case IconTrimMarks: {
        const int a = 14, b = 50, l = 10;
        p.drawLine(QPointF(a, 4), QPointF(a, 4 + l)); p.drawLine(QPointF(4, a), QPointF(4 + l, a));
        p.drawLine(QPointF(b, 4), QPointF(b, 4 + l)); p.drawLine(QPointF(60, a), QPointF(60 - l, a));
        p.drawLine(QPointF(a, 60), QPointF(a, 60 - l)); p.drawLine(QPointF(4, b), QPointF(4 + l, b));
        p.drawLine(QPointF(b, 60), QPointF(b, 60 - l)); p.drawLine(QPointF(60, b), QPointF(60 - l, b));
        p.drawLine(QPointF(28, 32), QPointF(36, 32));
        p.drawLine(QPointF(32, 28), QPointF(32, 36));
        break;
    }
    case IconTouchKeyboard: {
        p.drawRoundedRect(QRectF(22, 32, 38, 24), 4, 4);
        for (int i = 0; i < 4; ++i) p.drawPoint(QPointF(29 + i * 8, 40));
        p.drawLine(QPointF(30, 49), QPointF(52, 49));
        // finger
        p.drawRoundedRect(QRectF(8, 6, 9, 24), 4.5, 4.5);
        p.drawLine(QPointF(12.5, 30), QPointF(12.5, 36));
        break;
    }
    }
    p.end();
    return QIcon(pm);
}

// =====================================================================
//  Style sheet
// =====================================================================

QString KeeplyStudioDocker::applicationStyleSheet()
{
    // Dark Slate / Charcoal, Clip Studio Paint like.
    return QStringLiteral(R"QSS(
QMainWindow, QDialog { background-color: #2b2d31; }
QDockWidget { color: #d6d8dc; titlebar-close-icon: none; }
QDockWidget::title { background: #232528; padding: 5px 8px; border-bottom: 1px solid #17181a; }
QToolBar { background: #2b2d31; border: none; spacing: 3px; padding: 2px; }
QToolBar QToolButton { background: transparent; border: 1px solid transparent; border-radius: 4px; padding: 3px; }
QToolBar QToolButton:hover { background: #3a3d43; border-color: #4a4d55; }
QToolBar QToolButton:checked { background: #3d5a80; border-color: #5a82b4; }
QMenuBar { background: #232528; color: #d6d8dc; }
QMenuBar::item:selected { background: #3a3d43; }
QMenu { background: #2b2d31; color: #d6d8dc; border: 1px solid #17181a; }
QMenu::item:selected { background: #3d5a80; }
QStatusBar { background: #232528; color: #aeb1b8; }
)QSS");
}

namespace {

const char *kPanelStyle = R"QSS(
#keeplyRoot { background: #2b2d31; color: #d6d8dc; }
#keeplyRoot QLabel { color: #c4c7cd; }
#keeplyRoot QTabWidget::pane { border: 1px solid #1c1d20; background: #303237; top: -1px; }
#keeplyRoot QTabBar::tab { background: #232528; color: #aeb1b8; padding: 5px 9px; border: 1px solid #1c1d20; border-bottom: none; margin-right: 1px; }
#keeplyRoot QTabBar::tab:selected { background: #303237; color: #ffffff; border-top: 2px solid #5a82b4; }
#keeplyRoot QTabBar::tab:hover:!selected { background: #2f3136; }
#keeplyRoot QCheckBox { color: #d6d8dc; spacing: 6px; }
#keeplyRoot QCheckBox::indicator { width: 14px; height: 14px; border: 1px solid #5b5e66; border-radius: 3px; background: #1f2023; }
#keeplyRoot QCheckBox::indicator:checked { background: #5a82b4; border-color: #7aa2d4; }
#keeplyRoot QSpinBox, #keeplyRoot QDoubleSpinBox, #keeplyRoot QComboBox { background: #1f2023; color: #e8eaed; border: 1px solid #45484f; border-radius: 3px; padding: 2px 4px; min-height: 20px; }
#keeplyRoot QComboBox QAbstractItemView { background: #1f2023; color: #e8eaed; selection-background-color: #3d5a80; }
#keeplyRoot QSlider::groove:horizontal { height: 4px; background: #1a1b1e; border-radius: 2px; }
#keeplyRoot QSlider::sub-page:horizontal { background: #5a82b4; border-radius: 2px; }
#keeplyRoot QSlider::handle:horizontal { background: #e8eaed; width: 12px; margin: -5px 0; border-radius: 6px; }
#keeplyRoot QToolButton { background: #383b41; color: #d6d8dc; border: 1px solid #494c54; border-radius: 4px; padding: 4px; }
#keeplyRoot QToolButton:hover { background: #42454c; }
#keeplyRoot QToolButton:checked { background: #3d5a80; border-color: #7aa2d4; color: #ffffff; }
#keeplyRoot QPushButton { background: #383b41; color: #e8eaed; border: 1px solid #494c54; border-radius: 4px; padding: 5px 10px; }
#keeplyRoot QPushButton:hover { background: #42454c; }
#keeplyRoot QScrollArea { border: none; background: transparent; }
#keeplyRoot QFrame#keeplyHeader { background: #232528; border-bottom: 1px solid #17181a; }
#keeplyRoot QLabel#keeplySection { color: #8fb3e6; font-weight: bold; padding-top: 6px; }
)QSS";

QLabel *section(const QString &text)
{
    QLabel *l = new QLabel(text);
    l->setObjectName(QStringLiteral("keeplySection"));
    return l;
}

QDoubleSpinBox *makeDouble(double lo, double hi, double step, int decimals, const QString &suffix = QString())
{
    QDoubleSpinBox *s = new QDoubleSpinBox();
    s->setRange(lo, hi);
    s->setSingleStep(step);
    s->setDecimals(decimals);
    s->setSuffix(suffix);
    return s;
}

QSpinBox *makeInt(int lo, int hi, const QString &suffix = QString())
{
    QSpinBox *s = new QSpinBox();
    s->setRange(lo, hi);
    s->setSuffix(suffix);
    return s;
}

QSlider *makeSlider(int lo, int hi)
{
    QSlider *s = new QSlider(Qt::Horizontal);
    s->setRange(lo, hi);
    return s;
}

QWidget *scrollPage(QVBoxLayout *inner)
{
    QWidget *content = new QWidget();
    content->setLayout(inner);
    QScrollArea *area = new QScrollArea();
    area->setWidgetResizable(true);
    area->setFrameShape(QFrame::NoFrame);
    area->setWidget(content);
    return area;
}

} // namespace

// =====================================================================
//  Docker
// =====================================================================

KeeplyStudioDocker::KeeplyStudioDocker()
    : QDockWidget(i18n("KEEPLY Studio"))
    , m_cfg(KeeplyMangaConfig::instance())
    , m_smoothing(new KisSmoothingOptions(true))
{
    QWidget *root = new QWidget(this);
    root->setObjectName(QStringLiteral("keeplyRoot"));
    root->setStyleSheet(QString::fromLatin1(kPanelStyle));

    QVBoxLayout *layout = new QVBoxLayout(root);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    layout->addWidget(buildHeader());

    m_tabs = new QTabWidget();
    m_tabs->setDocumentMode(true);
    m_tabs->addTab(buildStrokeTab(),  icon(IconMouseAssist),     i18n("Traço"));
    m_tabs->addTab(buildPanelsTab(),  icon(IconGutter),          i18n("Quadros"));
    m_tabs->addTab(buildToneTab(),    icon(IconDots),            i18n("Retículas"));
    m_tabs->addTab(buildRulersTab(),  icon(IconPerspectiveCube), i18n("Réguas"));
    m_tabs->addTab(buildBalloonTab(), icon(IconBalloon),         i18n("Balões"));
    m_tabs->addTab(buildPageTab(),    icon(IconTrimMarks),       i18n("Página"));
    layout->addWidget(m_tabs, 1);

    setWidget(root);
    setMinimumWidth(280);

    connect(m_cfg, &KeeplyMangaConfig::changed, this, &KeeplyStudioDocker::slotConfigChanged);
    syncUiFromConfig();
}

KeeplyStudioDocker::~KeeplyStudioDocker() = default;

QToolButton *KeeplyStudioDocker::makeToggle(IconId id, const QString &text, const QString &tooltip, bool checked)
{
    QToolButton *b = new QToolButton();
    b->setIcon(icon(id));
    b->setIconSize(QSize(22, 22));
    b->setText(text);
    b->setToolTip(tooltip);
    b->setCheckable(true);
    b->setChecked(checked);
    b->setToolButtonStyle(text.isEmpty() ? Qt::ToolButtonIconOnly : Qt::ToolButtonTextBesideIcon);
    return b;
}

QWidget *KeeplyStudioDocker::makeRow(const QString &label, QWidget *field, IconId id)
{
    QWidget *row = new QWidget();
    QHBoxLayout *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(6);
    QLabel *ic = new QLabel();
    ic->setPixmap(icon(id).pixmap(18, 18));
    ic->setFixedSize(20, 20);
    h->addWidget(ic);
    QLabel *l = new QLabel(label);
    l->setMinimumWidth(92);
    h->addWidget(l);
    h->addWidget(field, 1);
    return row;
}

// ---------------------------------------------------------------------
//  Header: Command-bar like quick toggles
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildHeader()
{
    QFrame *header = new QFrame();
    header->setObjectName(QStringLiteral("keeplyHeader"));
    QHBoxLayout *h = new QHBoxLayout(header);
    h->setContentsMargins(6, 6, 6, 6);
    h->setSpacing(6);

    m_assistButton = makeToggle(IconMouseAssist, i18n("Uso Manual"),
                                i18n("Uso Manual: endireita retas, suaviza curvas e simula pressão ao desenhar com mouse"),
                                m_cfg->mouseAssistEnabled());
    m_assistButton->setMinimumHeight(34);
    connect(m_assistButton, &QToolButton::toggled, this, [this](bool on) {
        if (!m_updatingUi) m_cfg->setMouseAssistEnabled(on);
    });
    h->addWidget(m_assistButton);

    m_snapButton = makeToggle(IconMagnet, QString(), i18n("Snap magnético à régua ativa"), m_cfg->snapToRuler());
    m_snapButton->setMinimumHeight(34);
    connect(m_snapButton, &QToolButton::toggled, this, [this](bool on) {
        if (!m_updatingUi) m_cfg->setSnapToRuler(on);
    });
    h->addWidget(m_snapButton);

    QLabel *st = new QLabel();
    st->setPixmap(icon(IconStabilizer).pixmap(18, 18));
    st->setToolTip(i18n("Estabilizador"));
    h->addWidget(st);

    m_stabilizerQuick = makeSlider(0, 100);
    m_stabilizerQuick->setToolTip(i18n("Estabilizador de traço (0–100)"));
    connect(m_stabilizerQuick, &QSlider::valueChanged, this, &KeeplyStudioDocker::slotStabilizerChanged);
    h->addWidget(m_stabilizerQuick, 1);

    return header;
}

// ---------------------------------------------------------------------
//  Category E - Stroke, mouse & tablet
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildStrokeTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Modo Uso Manual (Mouse Assist)")));

    m_rectify = new QCheckBox(i18n("Retificar / suavizar ao soltar o clique"));
    m_rectify->setToolTip(i18n("Reta quase reta vira reta perfeita; curva vira Bézier cúbica suave (RDP + spline)"));
    connect(m_rectify, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setRectifyOnRelease(on); });
    v->addWidget(m_rectify);

    m_velocityTaper = new QCheckBox(i18n("Afinamento por velocidade (G-Pen)"));
    connect(m_velocityTaper, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setVelocityTaper(on); });
    v->addWidget(m_velocityTaper);

    m_orthoLock = new QCheckBox(i18n("Shift trava em 0° / 45° / 90°"));
    connect(m_orthoLock, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setOrthogonalLock(on); });
    v->addWidget(m_orthoLock);

    m_straightTol = makeDouble(0.5, 30.0, 0.5, 1, QStringLiteral("°"));
    m_straightTol->setToolTip(i18n("Desvio angular máximo para considerar o traço uma tentativa de reta"));
    connect(m_straightTol, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setStraightToleranceDeg(x); });
    v->addWidget(makeRow(i18n("Tolerância reta"), m_straightTol, IconMouseAssist));

    m_curveStrength = makeSlider(0, 100);
    m_curveStrength->setToolTip(i18n("0 = segue o traço original; 100 = curva bem suave"));
    connect(m_curveStrength, &QSlider::valueChanged, this, [this](int x) { if (!m_updatingUi) m_cfg->setCurveToleranceStrength(x / 100.0); });
    v->addWidget(makeRow(i18n("Suavização"), m_curveStrength, IconStabilizer));

    m_taperLength = makeInt(5, 400, QStringLiteral(" px"));
    connect(m_taperLength, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setTaperLengthPx(x); });
    v->addWidget(makeRow(i18n("Comprimento ponta"), m_taperLength, IconStylus));

    m_taperMin = makeSlider(1, 90);
    m_taperMin->setToolTip(i18n("Espessura mínima na ponta (% da pressão)"));
    connect(m_taperMin, &QSlider::valueChanged, this, [this](int x) { if (!m_updatingUi) m_cfg->setTaperMinPressure(x / 100.0); });
    v->addWidget(makeRow(i18n("Ponta mínima"), m_taperMin, IconStylus));

    m_speedThinning = makeSlider(0, 100);
    m_speedThinning->setToolTip(i18n("Quanto mais rápido o cursor, mais fino o traço"));
    connect(m_speedThinning, &QSlider::valueChanged, this, [this](int x) { if (!m_updatingUi) m_cfg->setSpeedThinning(x / 100.0); });
    v->addWidget(makeRow(i18n("Afinar c/ velocidade"), m_speedThinning, IconStylus));

    v->addWidget(section(i18n("Estabilizador de traço")));
    m_stabilizer = makeSlider(0, 100);
    connect(m_stabilizer, &QSlider::valueChanged, this, &KeeplyStudioDocker::slotStabilizerChanged);
    v->addWidget(makeRow(i18n("Nível (0–100)"), m_stabilizer, IconStabilizer));

    v->addWidget(section(i18n("Curva de pressão da caneta")));
    m_curveWidget = new KisCurveWidget(this);
    m_curveWidget->setMinimumSize(190, 150);
    m_curveWidget->setCurve(KisCubicCurve(KisConfig(true).pressureTabletCurve()));
    connect(m_curveWidget, &KisCurveWidget::modified, this, &KeeplyStudioDocker::slotPressureCurveModified);
    v->addWidget(m_curveWidget);

    v->addWidget(section(i18n("Botões da caneta (Stylus)")));
    const QStringList actions = {QStringLiteral("eraser"), QStringLiteral("eyedropper"),
                                 QStringLiteral("pan"), QStringLiteral("undo"), QStringLiteral("none")};
    const QStringList names = {i18n("Borracha"), i18n("Conta-gotas"), i18n("Mover tela"), i18n("Desfazer"), i18n("Nenhum")};
    auto fill = [&](QComboBox *c) {
        for (int i = 0; i < actions.size(); ++i) c->addItem(names[i], actions[i]);
    };
    m_stylus1 = new QComboBox(); fill(m_stylus1);
    m_stylus2 = new QComboBox(); fill(m_stylus2);
    connect(m_stylus1, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setStylusButton1(m_stylus1->currentData().toString()); });
    connect(m_stylus2, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setStylusButton2(m_stylus2->currentData().toString()); });
    v->addWidget(makeRow(i18n("Botão 1"), m_stylus1, IconStylus));
    v->addWidget(makeRow(i18n("Botão 2"), m_stylus2, IconStylus));

    v->addStretch(1);
    return scrollPage(v);
}

// ---------------------------------------------------------------------
//  Category A - Panels & layout
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildPanelsTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Corte de quadros (Panel Cutter)")));
    QLabel *hint = new QLabel(i18n("Corta o quadro por uma linha horizontal, vertical ou diagonal; cada quadro gerado recebe uma pasta com máscara (Clip to Frame)."));
    hint->setWordWrap(true);
    v->addWidget(hint);
    QPushButton *cut = new QPushButton(icon(IconPanelCut), i18n("Ferramenta de corte de quadros"));
    cut->setEnabled(false); // the cutter tool itself is a separate, still-to-be-written KisTool
    cut->setToolTip(i18n("Ferramenta de corte de quadros (em desenvolvimento)"));
    v->addWidget(cut);

    v->addWidget(section(i18n("Espaçamento de calha (Gutter)")));
    m_gutterMm = makeDouble(0.0, 100.0, 0.5, 2, QStringLiteral(" mm"));
    m_gutterPx = makeInt(0, 4000, QStringLiteral(" px"));
    connect(m_gutterMm, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setPanelGutterMm(x); });
    connect(m_gutterPx, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setGutterPx(x); });
    v->addWidget(makeRow(i18n("Calha (mm)"), m_gutterMm, IconGutter));
    v->addWidget(makeRow(i18n("Calha (px)"), m_gutterPx, IconGutter));

    v->addWidget(section(i18n("Borda do quadro (Frame Border)")));
    m_borderMm = makeDouble(0.0, 5.0, 0.05, 2, QStringLiteral(" mm"));
    connect(m_borderMm, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setFrameBorderMm(x); });
    v->addWidget(makeRow(i18n("Espessura"), m_borderMm, IconFrameBorder));

    m_borderColor = new QToolButton();
    m_borderColor->setText(i18n("Cor"));
    connect(m_borderColor, &QToolButton::clicked, this, [this]() {
        const QColor c = QColorDialog::getColor(m_cfg->frameBorderColor(), this, i18n("Cor da borda"));
        if (c.isValid()) m_cfg->setFrameBorderColor(c);
    });
    v->addWidget(makeRow(i18n("Cor da borda"), m_borderColor, IconFrameBorder));

    m_borderOnBleed = new QCheckBox(i18n("Desenhar borda em quadros sangrados (bleed)"));
    connect(m_borderOnBleed, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setFrameBorderOnBleed(on); });
    v->addWidget(m_borderOnBleed);

    v->addWidget(section(i18n("Auto-mascaramento")));
    m_clipToFrame = new QCheckBox(i18n("Clip to Frame: manter o traço dentro do quadro"));
    connect(m_clipToFrame, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setAutoClipToFrame(on); });
    v->addWidget(makeRow(QString(), m_clipToFrame, IconClipToFrame));

    v->addStretch(1);
    return scrollPage(v);
}

// ---------------------------------------------------------------------
//  Category B - Screentones
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildToneTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Retícula procedural (GLSL)")));
    m_lpi = makeInt(5, 200, QStringLiteral(" LPI"));
    m_lpi->setToolTip(i18n("Frequência de pontos: 60 LPI, 85 LPI..."));
    connect(m_lpi, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setToneLpi(x); });
    v->addWidget(makeRow(i18n("Frequência"), m_lpi, IconDots));

    m_toneAngle = makeInt(0, 179, QStringLiteral("°"));
    connect(m_toneAngle, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setToneAngle(x); });
    v->addWidget(makeRow(i18n("Ângulo"), m_toneAngle, IconAngle));

    m_tonePattern = new QComboBox();
    m_tonePattern->addItem(icon(IconDots), i18n("Pontos redondos"), int(KeeplyMangaConfig::PatternDot));
    m_tonePattern->addItem(icon(IconPatternShapes), i18n("Linhas paralelas"), int(KeeplyMangaConfig::PatternLine));
    m_tonePattern->addItem(icon(IconPatternShapes), i18n("Ruído (areia/grão)"), int(KeeplyMangaConfig::PatternNoise));
    m_tonePattern->addItem(icon(IconPatternShapes), i18n("Hachuras cruzadas"), int(KeeplyMangaConfig::PatternCross));
    connect(m_tonePattern, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setTonePattern(m_tonePattern->currentData().toInt()); });
    v->addWidget(makeRow(i18n("Padrão"), m_tonePattern, IconPatternShapes));

    m_toneDensity = makeSlider(0, 100);
    connect(m_toneDensity, &QSlider::valueChanged, this, [this](int x) { if (!m_updatingUi) m_cfg->setToneDensity(x / 100.0); });
    v->addWidget(makeRow(i18n("Densidade"), m_toneDensity, IconDots));

    v->addWidget(section(i18n("Extração de linha (LT Conversion)")));
    m_ltThreshold = makeSlider(0, 255);
    connect(m_ltThreshold, &QSlider::valueChanged, this, [this](int x) { if (!m_updatingUi) m_cfg->setLineExtractThreshold(x); });
    v->addWidget(makeRow(i18n("Limiar"), m_ltThreshold, IconLineExtract));
    m_ltThickness = makeDouble(0.1, 10.0, 0.1, 1, QStringLiteral(" px"));
    connect(m_ltThickness, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setLineExtractThickness(x); });
    v->addWidget(makeRow(i18n("Espessura"), m_ltThickness, IconLineExtract));

    v->addStretch(1);
    return scrollPage(v);
}

// ---------------------------------------------------------------------
//  Category C - Rulers & perspective
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildRulersTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Perspectiva")));
    m_perspective = new QComboBox();
    m_perspective->addItem(i18n("Desligada"), int(KeeplyMangaConfig::PerspectiveNone));
    m_perspective->addItem(i18n("1 ponto de fuga"), int(KeeplyMangaConfig::Perspective1Point));
    m_perspective->addItem(i18n("2 pontos de fuga"), int(KeeplyMangaConfig::Perspective2Point));
    m_perspective->addItem(i18n("3 pontos de fuga"), int(KeeplyMangaConfig::Perspective3Point));
    m_perspective->addItem(i18n("Lente olho de peixe"), int(KeeplyMangaConfig::PerspectiveFisheye));
    connect(m_perspective, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setPerspectiveType(m_perspective->currentData().toInt()); });
    v->addWidget(makeRow(i18n("Grade"), m_perspective, IconPerspectiveCube));

    v->addWidget(section(i18n("Linhas de foco (Focus Lines)")));
    m_focusType = new QComboBox();
    m_focusType->addItem(i18n("Radial (impacto)"), int(KeeplyMangaConfig::FocusRadial));
    m_focusType->addItem(i18n("Paralela (velocidade)"), int(KeeplyMangaConfig::FocusParallel));
    connect(m_focusType, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setFocusLineType(m_focusType->currentData().toInt()); });
    v->addWidget(makeRow(i18n("Tipo"), m_focusType, IconFocusLines));

    m_focusDensity = makeInt(5, 1000);
    connect(m_focusDensity, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setFocusDensity(x); });
    v->addWidget(makeRow(i18n("Densidade"), m_focusDensity, IconFocusLines));

    m_focusWidth = makeDouble(0.1, 50.0, 0.1, 1, QStringLiteral(" px"));
    connect(m_focusWidth, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setFocusLineWidth(x); });
    v->addWidget(makeRow(i18n("Espessura"), m_focusWidth, IconFocusLines));

    m_focusLength = makeInt(1, 100, QStringLiteral(" %"));
    connect(m_focusLength, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setFocusLengthPercent(x); });
    v->addWidget(makeRow(i18n("Comprimento"), m_focusLength, IconFocusLines));

    m_focusRandom = makeInt(0, 100, QStringLiteral(" %"));
    connect(m_focusRandom, QOverload<int>::of(&QSpinBox::valueChanged), this, [this](int x) { if (!m_updatingUi) m_cfg->setFocusRandomPercent(x); });
    v->addWidget(makeRow(i18n("Variação"), m_focusRandom, IconFocusLines));

    v->addStretch(1);
    return scrollPage(v);
}

// ---------------------------------------------------------------------
//  Category D - Balloons & text
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildBalloonTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Estilo de balão")));
    m_balloonShape = new QComboBox();
    m_balloonShape->addItem(icon(IconBalloon), i18n("Elíptico (fala)"), int(KeeplyMangaConfig::BalloonEllipse));
    m_balloonShape->addItem(icon(IconBalloon), i18n("Retangular"), int(KeeplyMangaConfig::BalloonRect));
    m_balloonShape->addItem(icon(IconBalloon), i18n("Pensamento (nuvem)"), int(KeeplyMangaConfig::BalloonThought));
    m_balloonShape->addItem(icon(IconBalloon), i18n("Grito (espinhos)"), int(KeeplyMangaConfig::BalloonShout));
    connect(m_balloonShape, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setBalloonShape(m_balloonShape->currentData().toInt()); });
    v->addWidget(makeRow(i18n("Forma"), m_balloonShape, IconBalloon));

    m_balloonBorder = makeDouble(0.5, 40.0, 0.5, 1, QStringLiteral(" px"));
    connect(m_balloonBorder, QOverload<double>::of(&QDoubleSpinBox::valueChanged), this, [this](double x) { if (!m_updatingUi) m_cfg->setBalloonBorderPx(x); });
    v->addWidget(makeRow(i18n("Borda"), m_balloonBorder, IconFrameBorder));

    v->addWidget(section(i18n("Direção de leitura")));
    m_textOrientation = new QComboBox();
    m_textOrientation->addItem(i18n("Horizontal (ocidental)"), false);
    m_textOrientation->addItem(i18n("Vertical, de cima p/ baixo (japonês)"), true);
    connect(m_textOrientation, QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this](int) { if (!m_updatingUi) m_cfg->setVerticalText(m_textOrientation->currentData().toBool()); });
    v->addWidget(makeRow(i18n("Texto"), m_textOrientation, IconTextOrientation));

    v->addStretch(1);
    return scrollPage(v);
}

// ---------------------------------------------------------------------
//  Category F - Page, colors & system
// ---------------------------------------------------------------------

QWidget *KeeplyStudioDocker::buildPageTab()
{
    QVBoxLayout *v = new QVBoxLayout();
    v->setSpacing(6);

    v->addWidget(section(i18n("Modelo de página (mangá japonês)")));
    m_pagePreset = new QComboBox();
    m_pagePreset->addItem(i18n("B4 – 600 dpi"), int(KeeplyMangaConfig::PresetB4_600));
    m_pagePreset->addItem(i18n("A4 – 600 dpi"), int(KeeplyMangaConfig::PresetA4_600));
    connect(m_pagePreset, QOverload<int>::of(&QComboBox::currentIndexChanged), this, &KeeplyStudioDocker::slotPresetChanged);
    v->addWidget(makeRow(i18n("Formato"), m_pagePreset, IconTrimMarks));

    m_pageInfo = new QLabel();
    m_pageInfo->setWordWrap(true);
    v->addWidget(m_pageInfo);

    QPushButton *guides = new QPushButton(icon(IconTrimMarks), i18n("Aplicar guias de corte, sangria e área segura"));
    connect(guides, &QPushButton::clicked, this, &KeeplyStudioDocker::slotApplyGuides);
    v->addWidget(guides);

    m_trimGuides = new QCheckBox(i18n("Mostrar guias de corte/sangria em novas páginas"));
    connect(m_trimGuides, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setShowTrimGuides(on); });
    v->addWidget(m_trimGuides);

    v->addWidget(section(i18n("Cor")));
    m_monochrome = new QCheckBox(i18n("Modo monocromático 1-bit (preto puro / transparente)"));
    connect(m_monochrome, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setMonochromeMode(on); });
    v->addWidget(makeRow(QString(), m_monochrome, IconMonochrome));

    v->addWidget(section(i18n("Sistema")));
    m_touchBlock = new QCheckBox(i18n("Bloquear desenho acidental com os dedos"));
    connect(m_touchBlock, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setBlockFingerDrawing(on); });
    v->addWidget(makeRow(QString(), m_touchBlock, IconTouchKeyboard));

    m_darkTheme = new QCheckBox(i18n("Tema escuro KEEPLY (reiniciar para aplicar)"));
    connect(m_darkTheme, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setApplyDarkTheme(on); });
    v->addWidget(m_darkTheme);

    m_mangaUi = new QCheckBox(i18n("Interface focada em mangá (ocultar ferramentas irrelevantes)"));
    connect(m_mangaUi, &QCheckBox::toggled, this, [this](bool on) { if (!m_updatingUi) m_cfg->setMangaFocusedUi(on); });
    v->addWidget(m_mangaUi);

    QPushButton *reset = new QPushButton(i18n("Restaurar padrões KEEPLY"));
    connect(reset, &QPushButton::clicked, this, &KeeplyStudioDocker::slotResetDefaults);
    v->addWidget(reset);

    v->addStretch(1);
    return scrollPage(v);
}

// =====================================================================
//  Sync / slots
// =====================================================================

void KeeplyStudioDocker::syncUiFromConfig()
{
    m_updatingUi = true;

    m_assistButton->setChecked(m_cfg->mouseAssistEnabled());
    m_snapButton->setChecked(m_cfg->snapToRuler());
    m_stabilizerQuick->setValue(m_cfg->stabilizer());

    m_rectify->setChecked(m_cfg->rectifyOnRelease());
    m_velocityTaper->setChecked(m_cfg->velocityTaper());
    m_orthoLock->setChecked(m_cfg->orthogonalLock());
    m_straightTol->setValue(m_cfg->straightToleranceDeg());
    m_curveStrength->setValue(qRound(m_cfg->curveToleranceStrength() * 100));
    m_taperLength->setValue(qRound(m_cfg->taperLengthPx()));
    m_taperMin->setValue(qRound(m_cfg->taperMinPressure() * 100));
    m_speedThinning->setValue(qRound(m_cfg->speedThinning() * 100));
    m_stabilizer->setValue(m_cfg->stabilizer());
    m_stylus1->setCurrentIndex(qMax(0, m_stylus1->findData(m_cfg->stylusButton1())));
    m_stylus2->setCurrentIndex(qMax(0, m_stylus2->findData(m_cfg->stylusButton2())));

    m_gutterMm->setValue(m_cfg->panelGutterMm());
    m_gutterPx->setValue(m_cfg->gutterPx());
    m_borderMm->setValue(m_cfg->frameBorderMm());
    m_borderOnBleed->setChecked(m_cfg->frameBorderOnBleed());
    m_clipToFrame->setChecked(m_cfg->autoClipToFrame());
    m_borderColor->setStyleSheet(QStringLiteral("background:%1;").arg(m_cfg->frameBorderColor().name()));

    m_lpi->setValue(qRound(m_cfg->toneLpi()));
    m_toneAngle->setValue(qRound(m_cfg->toneAngle()));
    m_tonePattern->setCurrentIndex(qMax(0, m_tonePattern->findData(m_cfg->tonePattern())));
    m_toneDensity->setValue(qRound(m_cfg->toneDensity() * 100));
    m_ltThreshold->setValue(m_cfg->lineExtractThreshold());
    m_ltThickness->setValue(m_cfg->lineExtractThickness());

    m_perspective->setCurrentIndex(qMax(0, m_perspective->findData(m_cfg->perspectiveType())));
    m_focusType->setCurrentIndex(qMax(0, m_focusType->findData(m_cfg->focusLineType())));
    m_focusDensity->setValue(m_cfg->focusDensity());
    m_focusWidth->setValue(m_cfg->focusLineWidth());
    m_focusLength->setValue(m_cfg->focusLengthPercent());
    m_focusRandom->setValue(m_cfg->focusRandomPercent());

    m_balloonShape->setCurrentIndex(qMax(0, m_balloonShape->findData(m_cfg->balloonShape())));
    m_balloonBorder->setValue(m_cfg->balloonBorderPx());
    m_textOrientation->setCurrentIndex(qMax(0, m_textOrientation->findData(m_cfg->verticalText())));

    m_pagePreset->setCurrentIndex(qMax(0, m_pagePreset->findData(m_cfg->canvasPreset())));
    m_trimGuides->setChecked(m_cfg->showTrimGuides());
    m_monochrome->setChecked(m_cfg->monochromeMode());
    m_touchBlock->setChecked(m_cfg->blockFingerDrawing());
    m_darkTheme->setChecked(m_cfg->applyDarkTheme());
    m_mangaUi->setChecked(m_cfg->mangaFocusedUi());

    const KeeplyMangaConfig::PagePreset pp = KeeplyMangaConfig::pagePreset(m_cfg->canvasPreset());
    m_pageInfo->setText(i18n("Acabada: %1 × %2 mm\nCom sangria (%3 mm): %4 × %5 mm = %6 × %7 px\nÁrea segura: %8 × %9 mm\nUse Arquivo ▸ Novo com essas medidas e depois aplique as guias.",
                             pp.finishedMm.width(), pp.finishedMm.height(), pp.bleedMm,
                             pp.canvasMm.width(), pp.canvasMm.height(),
                             KeeplyMangaConfig::mmToPx(pp.canvasMm.width(), pp.dpi),
                             KeeplyMangaConfig::mmToPx(pp.canvasMm.height(), pp.dpi),
                             pp.safeAreaMm.width(), pp.safeAreaMm.height()));

    m_updatingUi = false;
}

void KeeplyStudioDocker::slotConfigChanged()
{
    syncUiFromConfig();
    if (m_assistAction && m_assistAction->isChecked() != m_cfg->mouseAssistEnabled()) {
        QSignalBlocker b(m_assistAction);
        m_assistAction->setChecked(m_cfg->mouseAssistEnabled());
    }
    if (m_snapAction && m_snapAction->isChecked() != m_cfg->snapToRuler()) {
        QSignalBlocker b(m_snapAction);
        m_snapAction->setChecked(m_cfg->snapToRuler());
    }
}

void KeeplyStudioDocker::slotStabilizerChanged(int value)
{
    if (m_updatingUi) return;
    m_cfg->setStabilizer(value);

    // Apply to Krita's saved smoothing options (read by the freehand tools).
    if (value > 0) {
        m_smoothing->setSmoothingType(KisSmoothingOptions::STABILIZER);
        m_smoothing->setSmoothnessDistanceStabilizer(value);
    } else {
        m_smoothing->setSmoothingType(KisSmoothingOptions::NO_SMOOTHING);
    }
}

void KeeplyStudioDocker::slotPressureCurveModified()
{
    const QString curve = m_curveWidget->curve().toString();
    KisConfig(false).setPressureTabletCurve(curve);
    m_cfg->setPressureCurve(curve);
}

void KeeplyStudioDocker::slotPresetChanged(int)
{
    if (m_updatingUi) return;
    m_cfg->setCanvasPreset(m_pagePreset->currentData().toInt());
}

void KeeplyStudioDocker::slotResetDefaults()
{
    m_cfg->resetToDefaults();
}

void KeeplyStudioDocker::slotApplyGuides()
{
    if (!m_canvas || !m_canvas->image() || !m_canvas->viewManager() || !m_canvas->viewManager()->document()) {
        return;
    }

    const KeeplyMangaConfig::PagePreset pp = KeeplyMangaConfig::pagePreset(m_cfg->canvasPreset());
    KisImageSP image = m_canvas->image();
    const int W = image->width();
    const int H = image->height();
    const int bleed = KeeplyMangaConfig::mmToPx(pp.bleedMm, pp.dpi);
    const int safeW = KeeplyMangaConfig::mmToPx(pp.safeAreaMm.width(), pp.dpi);
    const int safeH = KeeplyMangaConfig::mmToPx(pp.safeAreaMm.height(), pp.dpi);

    // image pixel positions: trim box (finished size), bleed box (canvas edge is already the bleed),
    // and the centered safe area (inner frame).
    QList<qreal> xs = { qreal(bleed), qreal(W - bleed), (W - safeW) / 2.0, (W + safeW) / 2.0, W / 2.0 };
    QList<qreal> ys = { qreal(bleed), qreal(H - bleed), (H - safeH) / 2.0, (H + safeH) / 2.0, H / 2.0 };

    const KisCoordinatesConverter *conv = m_canvas->coordinatesConverter();
    QList<qreal> vertical, horizontal;
    for (qreal x : xs) vertical.append(conv->imageToDocument(QPointF(x, 0)).x());
    for (qreal y : ys) horizontal.append(conv->imageToDocument(QPointF(0, y)).y());

    KisGuidesConfig guides = m_canvas->viewManager()->document()->guidesConfig();
    guides.removeAllGuides();
    guides.setVerticalGuideLines(vertical);
    guides.setHorizontalGuideLines(horizontal);
    guides.setShowGuides(true);
    guides.setSnapToGuides(true);
    m_canvas->viewManager()->guidesManager()->setGuidesConfig(guides);
}

// =====================================================================
//  Canvas observer
// =====================================================================

void KeeplyStudioDocker::bindMouseAssistAction()
{
    if (!m_canvas || !m_canvas->viewManager()) return;
    KisActionManager *am = m_canvas->viewManager()->actionManager();
    if (!am) return;

    KisAction *assist = am->createAction(QStringLiteral("keeply_mouse_assist"));
    if (assist && assist != m_assistAction) {
        m_assistAction = assist;
        m_assistAction->setCheckable(true);
        m_assistAction->setIcon(icon(IconMouseAssist));
        m_assistAction->setChecked(m_cfg->mouseAssistEnabled());
        connect(m_assistAction, &QAction::toggled, this, [this](bool on) { m_cfg->setMouseAssistEnabled(on); });
    }

    KisAction *snap = am->createAction(QStringLiteral("keeply_snap_ruler"));
    if (snap && snap != m_snapAction) {
        m_snapAction = snap;
        m_snapAction->setCheckable(true);
        m_snapAction->setIcon(icon(IconMagnet));
        m_snapAction->setChecked(m_cfg->snapToRuler());
        connect(m_snapAction, &QAction::toggled, this, [this](bool on) { m_cfg->setSnapToRuler(on); });
    }
}

void KeeplyStudioDocker::setCanvas(KoCanvasBase *canvas)
{
    setEnabled(canvas != nullptr);
    m_canvas = dynamic_cast<KisCanvas2 *>(canvas);
    if (m_canvas) {
        bindMouseAssistAction();
    }
}

void KeeplyStudioDocker::unsetCanvas()
{
    setEnabled(false);
    m_canvas = nullptr;
}
