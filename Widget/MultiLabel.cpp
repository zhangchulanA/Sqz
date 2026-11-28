#include "MultiLabel.h"
#include <QPainter>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QFontMetrics>
#include <QStyleOption>

MultiLabel::MultiLabel(QWidget *parent)
    : QLabel(parent)
{
    init();
}

MultiLabel::MultiLabel(const QString &text, QWidget *parent)
    : QLabel(text, parent)
{
    init();
}

MultiLabel::~MultiLabel() = default;

void MultiLabel::init()
{
    setAttribute(Qt::WA_Hover, true);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Preferred);

    m_blinkTimer = new QTimer(this);
    m_blinkTimer->setTimerType(Qt::CoarseTimer);
    connect(m_blinkTimer, &QTimer::timeout, this, &MultiLabel::onBlinkTimeout);
}

// ================= 内容设置 =================
void MultiLabel::setText(const QString &text)
{
    QLabel::setText(text);
    update();
    updateGeometry();
}

void MultiLabel::setPixmap(const QPixmap &pixmap)
{
    m_pixmap = pixmap;
    update();
    updateGeometry();
}

void MultiLabel::setDisplayMode(DisplayMode mode)
{
    if (m_mode == mode)
        return;

    m_mode = mode;
    if (m_mode != PixmapOnly) {
        m_blinkTimer->stop();
        m_blinkVisible = true;
    }
    update();
    updateGeometry();
}

void MultiLabel::setPixmapScalingEnabled(bool enabled)
{
    m_pixmapScaling = enabled;
    update();
    updateGeometry();
}

void MultiLabel::setSpacing(int px)
{
    m_spacing = qMax(0, px);
    update();
    updateGeometry();
}

// ================= 闪烁 =================
void MultiLabel::setBlinkEnabled(bool enabled)
{
    if (enabled && m_mode != PixmapOnly) {
        return;
    }
    m_blinkEnabled = enabled;
    if (enabled) {
        m_blinkVisible = true;
        m_blinkTimer->start(qMax(50, m_blinkTimer->interval()));
    } else {
        m_blinkTimer->stop();
        m_blinkVisible = true;
        update();
    }
}

void MultiLabel::setBlinkInterval(int msec)
{
    m_blinkTimer->setInterval(qMax(50, msec));
    if (m_blinkTimer->isActive())
        m_blinkTimer->start(m_blinkTimer->interval());
}

bool MultiLabel::isBlinkEnabled() const
{
    return m_blinkEnabled;
}

void MultiLabel::onBlinkTimeout()
{
    if (m_mode != PixmapOnly)
        return;

    m_blinkVisible = !m_blinkVisible;
    update();
}

void MultiLabel::setTextColor(const QColor &color)
{
    m_textColor = color;
    update();
}

// ================= 点击切换状态 =================
void MultiLabel::setChecked(bool checked)
{
    if (m_checked == checked)
        return;
    m_checked = checked;
    update();
    emit toggled(m_checked);
}

// ================= 尺寸提示 =================
QSize MultiLabel::sizeHint() const
{
    if (m_mode == TextOnly)
        return QLabel::sizeHint();

    if (m_mode == PixmapOnly) {
        if (!m_pixmap.isNull() && !m_pixmapScaling)
            return m_pixmap.size();
        return QSize(120, 120);
    }

    int w = m_pixmap.isNull() ? 80 : m_pixmap.width();
    int imgH = m_pixmap.isNull() ? 80 : m_pixmap.height();
    QFontMetrics fm(font());
    int textH = fm.height();
    return QSize(w, imgH + m_spacing + textH);
}

int MultiLabel::heightForWidth(int w) const
{
    if (m_mode == TextOnly)
        return QLabel::heightForWidth(w);

    if (m_mode == PixmapOnly) {
        if (m_pixmap.isNull() || !m_pixmapScaling)
            return sizeHint().height();
        if (m_pixmap.width() > 0)
            return qRound(static_cast<qreal>(w) * m_pixmap.height() / m_pixmap.width());
        return sizeHint().height();
    }

    int imgH = 0;
    if (!m_pixmap.isNull() && m_pixmap.width() > 0 && m_pixmapScaling) {
        imgH = qRound(static_cast<qreal>(w) * m_pixmap.height() / m_pixmap.width());
    } else if (!m_pixmap.isNull()) {
        imgH = m_pixmap.height();
    }
    QFontMetrics fm(font());
    return imgH + m_spacing + fm.height();
}

// ================= 绘制 =================
void MultiLabel::paintEvent(QPaintEvent *event)
{
    if (m_mode == TextOnly) {
        QLabel::paintEvent(event);
        return;
    }

    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::SmoothPixmapTransform, true);

    QStyleOption opt;
    opt.init(this);
    style()->drawPrimitive(QStyle::PE_Widget, &opt, &painter, this);

    if (m_mode == PixmapOnly) {
        if (m_blinkEnabled && !m_blinkVisible)
            return;
        drawPixmapOnly(painter);
    } else if (m_mode == PixmapWithText) {
        drawPixmapWithText(painter);
    }
}

void MultiLabel::drawPixmapOnly(QPainter &painter)
{
    if (m_pixmap.isNull())
        return;

    QRect targetRect = contentsRect();
    QPixmap displayPixmap = m_pixmap;
    if (m_pixmapScaling) {
        displayPixmap = m_pixmap.scaled(
            targetRect.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation
        );
    }
    QRect pixRect(QPoint(0, 0), displayPixmap.size());
    pixRect.moveCenter(targetRect.center());
    painter.drawPixmap(pixRect, displayPixmap);
}

void MultiLabel::drawPixmapWithText(QPainter &painter)
{
    const QRect content = contentsRect();
    if (content.isEmpty())
        return;

    QFontMetrics fm(painter.font());
    const int textHeight = fm.height();

    // 修复文字显示不全：文字区精确等于字体行高
    const QRect textArea(content.left(),
                         content.bottom() - textHeight + 1,
                         content.width(),
                         textHeight);

    QRect imageArea(content.left(),
                    content.top(),
                    content.width(),
                    content.height() - textHeight - m_spacing);
    if (imageArea.height() < 0)
        imageArea.setHeight(0);

    // 绘制图片
    if (!m_pixmap.isNull() && imageArea.height() > 0) {
        QPixmap displayPixmap = m_pixmap;
        if (m_pixmapScaling) {
            displayPixmap = m_pixmap.scaled(
                imageArea.size(), Qt::KeepAspectRatio, Qt::SmoothTransformation
            );
        }
        QRect pixRect(QPoint(0, 0), displayPixmap.size());
        pixRect.moveCenter(imageArea.center());
        painter.drawPixmap(pixRect, displayPixmap);
    }

    // 绘制文字（基于 baseline 绘制，避免 descent 被裁剪）
    QString drawText = this->text();
    if (drawText.isEmpty())
        return;

//    drawText = fm.elidedText(drawText, Qt::ElideRight, textArea.width());

    QFont textFont = painter.font();
    while (fm.horizontalAdvance(drawText) > textArea.width() && textFont.pointSize() > 6) {
        textFont.setPointSize(textFont.pointSize()-1);
        fm = QFontMetrics(textFont);
    }
    painter.setFont(textFont);

    const int textWidth = fm.horizontalAdvance(drawText);
    const int x         = textArea.left() + (textArea.width() - textWidth) / 2;
    const int baseline  = textArea.top() + fm.ascent();

    painter.setPen(m_textColor);
    painter.drawText(QPoint(x, baseline), drawText);
}

// ================= 事件 =================
void MultiLabel::resizeEvent(QResizeEvent *event)
{
    QLabel::resizeEvent(event);
    if (m_mode != TextOnly)
        update();
}

void MultiLabel::mouseReleaseEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton) {
        setChecked(!m_checked); // 内部已 emit toggled
        emit clicked();
    }
    QLabel::mouseReleaseEvent(event);
}
