#include "IconCheck.h"
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QPixmap>
#include <QFocusEvent>
#include <QEvent>
#include <QStyle>

static QColor blendColor(const QColor &a, const QColor &b, qreal t)
{
    t = qBound<qreal>(0.0, t, 1.0);
    return QColor::fromRgbF(
        a.redF()   + (b.redF()   - a.redF())   * t,
        a.greenF() + (b.greenF() - a.greenF()) * t,
        a.blueF()  + (b.blueF()  - a.blueF())  * t,
        a.alphaF() + (b.alphaF() - a.alphaF()) * t);
}

static QColor overlayColor(const QColor &base, const QColor &overlay)
{
    const qreal a = overlay.alphaF();
    if (a <= 0.0) return base;
    return QColor::fromRgbF(
        base.redF()   * (1 - a) + overlay.redF()   * a,
        base.greenF() * (1 - a) + overlay.greenF() * a,
        base.blueF()  * (1 - a) + overlay.blueF()  * a,
        base.alphaF());
}

IconCheck::IconCheck(QWidget *parent)
    : QPushButton(parent)
{
    init();
}

IconCheck::IconCheck(const QIcon &checkedIcon, const QIcon &uncheckedIcon, QWidget *parent)
    : QPushButton(parent)
{
    init();
    setCustomIcons(checkedIcon, uncheckedIcon);
    setVisualStyle(CustomIconStyle);
}

IconCheck::~IconCheck() = default;

void IconCheck::init()
{
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setAttribute(Qt::WA_Hover, true);
    setCursor(Qt::PointingHandCursor);
    setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    setFlat(true);

    m_anim = new QPropertyAnimation(this, "progress", this);
    m_anim->setEasingCurve(QEasingCurve::OutCubic); // 使用更平滑的动画曲线
    m_anim->setDuration(m_animationDuration);
}

// ---------------------------------------------------------------- 三态状态管理

Qt::CheckState IconCheck::checkState() const { return m_checkState; }

void IconCheck::setCheckState(Qt::CheckState state)
{
    if (m_checkState == state) return;

    bool wasChecked = (m_checkState == Qt::Checked);
    bool isNowChecked = (state == Qt::Checked);

    m_checkState = state;

    // 拦截基类信号避免重复触发，然后再同步内部状态
    QAbstractButton::blockSignals(true);
    QAbstractButton::setChecked(isNowChecked);
    QAbstractButton::blockSignals(false);

    startAnimation();
    emit checkStateChanged(m_checkState);

    // 只有在 Checked 和 Unchecked 互相切换时，才发出 toggled
    if (wasChecked != isNowChecked) {
        emit toggled(isNowChecked);
    }
    update();
}

bool IconCheck::isTristate() const { return m_tristate; }
void IconCheck::setTristate(bool y) { m_tristate = y; }

void IconCheck::setChecked(bool checked)
{
    setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}

void IconCheck::nextCheckState()
{
    if (m_tristate) {
        switch (m_checkState) {
        case Qt::Unchecked:        setCheckState(Qt::PartiallyChecked); break;
        case Qt::PartiallyChecked: setCheckState(Qt::Checked);          break;
        case Qt::Checked:          setCheckState(Qt::Unchecked);        break;
        }
    } else {
        setCheckState(m_checkState == Qt::Checked ? Qt::Unchecked : Qt::Checked);
    }
}

// ---------------------------------------------------------------- 动画
qreal IconCheck::progress() const { return m_progress; }
void IconCheck::setProgress(qreal p) {
    if (qFuzzyCompare(m_progress + 1.0, p + 1.0)) return;
    m_progress = p;
    update();
}

void IconCheck::startAnimation()
{
    qreal target = 0.0;
    switch (m_checkState) {
    case Qt::Checked:          target = 1.0; break;
    case Qt::PartiallyChecked: target = 0.5; break;
    default:                   target = 0.0; break;
    }

    if (m_anim) m_anim->stop();

    if (m_animationDuration <= 0 || qFuzzyCompare(m_progress + 1.0, target + 1.0)) {
        setProgress(target);
        return;
    }

    m_anim->setStartValue(m_progress);
    m_anim->setEndValue(target);
    m_anim->setDuration(m_animationDuration);
    m_anim->start();
}

// ---------------------------------------------------------------- 事件
void IconCheck::enterEvent(QEvent *e)  { QPushButton::enterEvent(e);  update(); }
void IconCheck::leaveEvent(QEvent *e)  { QPushButton::leaveEvent(e);  update(); }
void IconCheck::focusInEvent(QFocusEvent *e)  { QPushButton::focusInEvent(e);  update(); }
void IconCheck::focusOutEvent(QFocusEvent *e) { QPushButton::focusOutEvent(e); update(); }
void IconCheck::changeEvent(QEvent *e)
{
    QPushButton::changeEvent(e);
    if (e->type() == QEvent::EnabledChange) update();
}

// ---------------------------------------------------------------- 绘制
void IconCheck::paintEvent(QPaintEvent *)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    p.setRenderHint(QPainter::SmoothPixmapTransform, true);

    const qreal margin = hasFocus() ? 2.0 : 0.0;
    QRectF r = QRectF(rect()).adjusted(margin, margin, -margin, -margin);

    switch (m_style) {
    case CheckIconStyle:   drawCheckIconStyle(p, r);   break;
    case CircleDotStyle:   drawCircleDotStyle(p, r);   break;
    case SwitchStyle:      drawSwitchStyle(p, r);      break;
    case CardStyle:        drawCardStyle(p, r);        break;
    case MinimalStyle:     drawMinimalStyle(p, r);     break;
    case CustomIconStyle:  drawCustomIconStyle(p, r);  break;
    }

    if (m_textVisible && !text().isEmpty()) {
        QRectF tr = r.adjusted(r.height() * 1.2, 0, 0, 0);
        p.setPen(palette().color(QPalette::ButtonText));
        p.drawText(tr, Qt::AlignLeft | Qt::AlignVCenter, text());
    }
    //绘制蓝色虚线边框
//    if (hasFocus()) drawFocusFrame(p, QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5));
}

void IconCheck::drawFocusFrame(QPainter &p, const QRectF &rect)
{
    if (!isEnabled()) return;
    QPen pen(m_focusColor, 1.0, Qt::CustomDashLine);
    pen.setDashPattern(QVector<qreal>() << 3.0 << 2.0);
    p.save();
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawRoundedRect(rect, m_borderRadius + 2, m_borderRadius + 2);
    p.restore();
}

void IconCheck::drawCheckIconStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 1 || r.height() <= 1) return;

    const qreal radius = qMin<qreal>(m_borderRadius, qMin(r.width(), r.height()) / 2.0);
    QColor bg, border, mark;

    if (!isEnabled()) {
        bg     = blendColor(m_disabledColor.lighter(112), m_checkedColor.lighter(160), m_progress);
        border = m_disabledColor.darker(115);
        mark   = QColor(255, 255, 255, 220);
    } else {
        bg     = blendColor(m_uncheckedColor, m_checkedColor, m_progress);
        border = blendColor(m_borderColor, m_checkedColor, m_progress);
        mark   = m_checkMarkColor;
        if (isDown()) {
            bg     = overlayColor(bg, m_pressedColor);
            border = overlayColor(border, m_pressedColor);
        } else if (underMouse()) {
            bg     = overlayColor(bg, m_hoverColor);
            border = overlayColor(border, m_hoverColor);
        }
    }

    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(bg);
    p.drawRoundedRect(r, radius, radius);

    if (m_borderWidth > 0) {
        const qreal hw = m_borderWidth / 2.0;
        QRectF br = r.adjusted(hw, hw, -hw, -hw);
        const qreal br2 = qMax<qreal>(0.0, radius - hw);
        QPen pen(border, m_borderWidth);
        pen.setJoinStyle(Qt::RoundJoin);
        p.setPen(pen);
        p.setBrush(Qt::NoBrush);
        p.drawRoundedRect(br, br2, br2);
    }
    p.restore();

    if (m_checkState == Qt::PartiallyChecked)
        drawPartialMark(p, r, qMin<qreal>(1.0, m_progress * 2.0), mark);
    else
        drawCheckMark(p, r, m_progress, mark);
}

void IconCheck::drawCircleDotStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 1 || r.height() <= 1) return;

    const qreal side = qMin(r.width(), r.height());
    QRectF circle(r.center().x() - side / 2.0, r.center().y() - side / 2.0, side, side);

    QColor ring = blendColor(m_borderColor, m_checkedColor, m_progress);
    QColor fill = m_uncheckedColor;
    QColor dot  = m_checkedColor;

    if (!isEnabled()) {
        ring = m_disabledColor.darker(115);
        fill = m_disabledColor.lighter(120);
        dot  = m_disabledColor.darker(105);
    } else {
        if (isDown()) fill = overlayColor(fill, m_pressedColor);
        else if (underMouse()) fill = overlayColor(fill, m_hoverColor);
    }

    p.save();
    p.setPen(QPen(ring, m_borderWidth));
    p.setBrush(fill);
    p.drawEllipse(circle);

    if (m_progress > 0.001) {
        const qreal maxR = (side / 2.0 - m_borderWidth) * 0.62;
        const qreal dotR = maxR * m_progress;
        if (m_checkState == Qt::PartiallyChecked) {
            const qreal hw = dotR * 0.9;
            QRectF bar(circle.center().x() - hw, circle.center().y() - qMax<qreal>(1.2, dotR * 0.35),
                       hw * 2, qMax<qreal>(2.4, dotR * 0.7));
            p.setPen(Qt::NoPen);
            p.setBrush(dot);
            p.drawRoundedRect(bar, bar.height() / 2.0, bar.height() / 2.0);
        } else {
            p.setPen(Qt::NoPen);
            p.setBrush(dot);
            p.drawEllipse(circle.center(), dotR, dotR);
        }
    }
    p.restore();
}

void IconCheck::drawSwitchStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 2 || r.height() <= 2) return;

    const qreal h = r.height();
    const qreal radius = h / 2.0;
    QColor track = blendColor(m_borderColor, m_checkedColor, m_progress);

    if (!isEnabled()) {
        track = blendColor(m_disabledColor, m_checkedColor.lighter(150), m_progress);
    } else if (isDown()) {
        track = overlayColor(track, m_pressedColor);
    } else if (underMouse()) {
        track = overlayColor(track, m_hoverColor);
    }

    p.save();
    p.setPen(Qt::NoPen);
    p.setBrush(track);
    p.drawRoundedRect(r, radius, radius);

    const qreal pad   = qMax<qreal>(2.0, h * 0.08);
    const qreal knobD = h - pad * 2;
    if (knobD > 0) {
        const qreal x0 = r.left() + pad;
        const qreal x1 = r.right() - pad - knobD;
        const qreal kx = x0 + (x1 - x0) * m_progress;
        QRectF knob(kx, r.top() + pad, knobD, knobD);

        p.setBrush(QColor(0, 0, 0, 45));
        p.drawEllipse(knob.translated(0, 0.8));

        QColor knobColor = isEnabled() ? QColor(0xFF, 0xFF, 0xFF) : QColor(0xF7, 0xF7, 0xF7);
        p.setBrush(knobColor);
        p.drawEllipse(knob);
    }
    p.restore();
}

void IconCheck::drawCardStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 1 || r.height() <= 1) return;

    const qreal radius = qMin<qreal>(m_borderRadius, qMin(r.width(), r.height()) / 2.0);
    QColor bg     = m_uncheckedColor;
    QColor border = m_borderColor;
    qreal  bw     = m_borderWidth;

    if (m_progress > 0.001) {
        bg     = blendColor(m_uncheckedColor, blendColor(m_checkedColor, Qt::white, 0.80), m_progress);
        border = blendColor(m_borderColor, m_checkedColor, m_progress);
        bw     = m_borderWidth + m_progress * 1.0;
    }

    QColor mark = m_checkedColor;
    if (!isEnabled()) {
        bg     = m_disabledColor.lighter(120);
        border = m_disabledColor.darker(110);
        mark   = m_disabledColor.darker(130);
    } else if (isDown()) {
        bg = overlayColor(bg, m_pressedColor);
    } else if (underMouse()) {
        bg = overlayColor(bg, m_hoverColor);
    }

    p.save();
    const qreal hw = bw / 2.0;
    p.setPen(QPen(border, bw));
    p.setBrush(bg);
    p.drawRoundedRect(r.adjusted(hw, hw, -hw, -hw), radius, radius);

    if (m_checkState == Qt::PartiallyChecked)
        drawPartialMark(p, r, qMin<qreal>(1.0, m_progress * 2.0), mark);
    else
        drawCheckMark(p, r, m_progress, mark);
    p.restore();
}

void IconCheck::drawMinimalStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 1 || r.height() <= 1) return;

    QColor mark = isEnabled() ? m_checkedColor : m_disabledColor.darker(120);

    if (isEnabled() && underMouse()) {
        p.save();
        p.setPen(Qt::NoPen);
        p.setBrush(overlayColor(Qt::transparent, m_hoverColor));
        p.drawRoundedRect(rect, m_borderRadius, m_borderRadius);
        p.restore();
    }

    if (m_checkState == Qt::PartiallyChecked)
        drawPartialMark(p, r, qMin<qreal>(1.0, m_progress * 2.0), mark);
    else
        drawCheckMark(p, r, m_progress, mark);
}

void IconCheck::drawCustomIconStyle(QPainter &p, const QRectF &rect)
{
    QRectF r = rect.adjusted(m_innerPadding, m_innerPadding, -m_innerPadding, -m_innerPadding);
    if (r.width() <= 1 || r.height() <= 1) return;

    QIcon icon;
    if (m_checkState == Qt::PartiallyChecked && !m_partialIcon.isNull())
        icon = m_partialIcon;
    else if (m_checkState == Qt::Checked)
        icon = m_checkedIcon;
    else
        icon = m_uncheckedIcon;

    if (icon.isNull()) {
        drawCheckIconStyle(p, rect);
        return;
    }

    const QSize iconSize(qMax(1, int(r.width())), qMax(1, int(r.height())));
    QPixmap pm = icon.pixmap(iconSize);
    if (pm.isNull()) return;

    QRectF target(0, 0, pm.width(), pm.height());
    target.moveCenter(r.center());

    p.save();
    if (!isEnabled()) p.setOpacity(0.45);
    p.drawPixmap(target.topLeft(), pm);
    p.restore();
}

void IconCheck::drawCheckMark(QPainter &p, const QRectF &r, qreal t, const QColor &color)
{
    if (t <= 0.001 || color.alpha() == 0) return;
    t = qBound<qreal>(0.0, t, 1.0);

    QPainterPath path;
    const qreal x0 = r.left() + r.width() * 0.22;
    const qreal y0 = r.top()  + r.height() * 0.50;
    const qreal x1 = r.left() + r.width() * 0.42;
    const qreal y1 = r.top()  + r.height() * 0.72;
    const qreal x2 = r.left() + r.width() * 0.78;
    const qreal y2 = r.top()  + r.height() * 0.28;

    path.moveTo(x0, y0);
    path.lineTo(x1, y1);
    path.lineTo(x2, y2);

    const qreal penW = qMax<qreal>(1.6, qMin(r.width(), r.height()) * 0.14);
    QPen pen(color, penW, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin);

    const qreal pathLen = path.length();
    if (pathLen <= 0.0) return;

    if (t < 1.0) {
        const qreal unit = pathLen / penW;
        pen.setDashPattern(QVector<qreal>() << qMax<qreal>(0.001, unit * t) << (unit * 2.0 + 1.0));
    }

    p.save();
    p.setPen(pen);
    p.setBrush(Qt::NoBrush);
    p.drawPath(path);
    p.restore();
}

void IconCheck::drawPartialMark(QPainter &p, const QRectF &r, qreal t, const QColor &color)
{
    if (t <= 0.001 || color.alpha() == 0) return;
    t = qBound<qreal>(0.0, t, 1.0);

    const qreal penW = qMax<qreal>(1.6, qMin(r.width(), r.height()) * 0.14);
    QPointF a(r.left() + r.width() * 0.28, r.center().y());
    QPointF b(r.left() + r.width() * 0.72, r.center().y());

    p.save();
    p.setPen(QPen(color, penW, Qt::SolidLine, Qt::RoundCap));
    p.drawLine(a, a + (b - a) * t);
    p.restore();
}

QSize IconCheck::sizeHint() const
{
    const int s = qMax(20, fontMetrics().height()); // 默认稍微调大一点点
    if (m_style == SwitchStyle) return QSize(s * 2, s);
    return QSize(s, s);
}

QSize IconCheck::minimumSizeHint() const { return QSize(14, 14); }

// ---------------------------------------------------------------- 属性 Getter/Setter 实现

IconCheck::VisualStyle IconCheck::visualStyle() const { return m_style; }
void IconCheck::setVisualStyle(VisualStyle style) {
    if (m_style == style) return;
    m_style = style;
    updateGeometry();
    update();
}

QColor IconCheck::checkedColor() const { return m_checkedColor; }
void IconCheck::setCheckedColor(const QColor &c) { if (m_checkedColor != c) { m_checkedColor = c; update(); } }

QColor IconCheck::uncheckedColor() const { return m_uncheckedColor; }
void IconCheck::setUncheckedColor(const QColor &c) { if (m_uncheckedColor != c) { m_uncheckedColor = c; update(); } }

QColor IconCheck::hoverColor() const { return m_hoverColor; }
void IconCheck::setHoverColor(const QColor &c) { if (m_hoverColor != c) { m_hoverColor = c; update(); } }

QColor IconCheck::pressedColor() const { return m_pressedColor; }
void IconCheck::setPressedColor(const QColor &c) { if (m_pressedColor != c) { m_pressedColor = c; update(); } }

QColor IconCheck::borderColor() const { return m_borderColor; }
void IconCheck::setBorderColor(const QColor &c) { if (m_borderColor != c) { m_borderColor = c; update(); } }

QColor IconCheck::checkMarkColor() const { return m_checkMarkColor; }
void IconCheck::setCheckMarkColor(const QColor &c) { if (m_checkMarkColor != c) { m_checkMarkColor = c; update(); } }

QColor IconCheck::disabledColor() const { return m_disabledColor; }
void IconCheck::setDisabledColor(const QColor &c) { if (m_disabledColor != c) { m_disabledColor = c; update(); } }

QColor IconCheck::focusColor() const { return m_focusColor; }
void IconCheck::setFocusColor(const QColor &c) { if (m_focusColor != c) { m_focusColor = c; update(); } }

int IconCheck::borderRadius() const { return m_borderRadius; }
void IconCheck::setBorderRadius(int r) {
    r = qMax(0, r);
    if (m_borderRadius != r) { m_borderRadius = r; update(); }
}

int IconCheck::borderWidth() const { return m_borderWidth; }
void IconCheck::setBorderWidth(int w) {
    w = qMax(0, w);
    if (m_borderWidth != w) { m_borderWidth = w; update(); }
}

int IconCheck::innerPadding() const { return m_innerPadding; }
void IconCheck::setInnerPadding(int p) {
    p = qMax(0, p);
    if (m_innerPadding != p) { m_innerPadding = p; update(); }
}

int IconCheck::animationDuration() const { return m_animationDuration; }
void IconCheck::setAnimationDuration(int ms) {
    ms = qMax(0, ms);
    if (m_animationDuration != ms) {
        m_animationDuration = ms;
        if (m_anim) m_anim->setDuration(ms);
    }
}

bool IconCheck::isTextVisible() const { return m_textVisible; }
void IconCheck::setTextVisible(bool v) {
    if (m_textVisible != v) { m_textVisible = v; update(); }
}

void IconCheck::setCustomIcons(const QIcon &checkedIcon, const QIcon &uncheckedIcon, const QIcon &partialIcon) {
    m_checkedIcon   = checkedIcon;
    m_uncheckedIcon = uncheckedIcon;
    m_partialIcon   = partialIcon;
    update();
}

QIcon IconCheck::checkedIcon() const { return m_checkedIcon; }
QIcon IconCheck::uncheckedIcon() const { return m_uncheckedIcon; }
QIcon IconCheck::partialIcon() const { return m_partialIcon; }
