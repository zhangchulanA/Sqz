#ifndef ICONCHECK_H
#define ICONCHECK_H

#include <QPushButton>
#include <QColor>
#include <QIcon>

class QPropertyAnimation;

/**
 * @brief 纯图标勾选按钮（功能等同于 QCheckBox，但无文字，完全自绘）
 * 类名：IconCheck
 */
class IconCheck : public QPushButton
{
    Q_OBJECT

    Q_PROPERTY(qreal progress       READ progress        WRITE setProgress)
    Q_PROPERTY(QColor checkedColor  READ checkedColor    WRITE setCheckedColor)
    Q_PROPERTY(QColor uncheckedColor READ uncheckedColor WRITE setUncheckedColor)
    Q_PROPERTY(QColor hoverColor    READ hoverColor      WRITE setHoverColor)
    Q_PROPERTY(QColor pressedColor  READ pressedColor    WRITE setPressedColor)
    Q_PROPERTY(QColor borderColor   READ borderColor     WRITE setBorderColor)
    Q_PROPERTY(QColor checkMarkColor READ checkMarkColor WRITE setCheckMarkColor)
    Q_PROPERTY(QColor disabledColor READ disabledColor   WRITE setDisabledColor)
    Q_PROPERTY(QColor focusColor    READ focusColor      WRITE setFocusColor)
    Q_PROPERTY(int    borderRadius  READ borderRadius    WRITE setBorderRadius)
    Q_PROPERTY(int    borderWidth   READ borderWidth     WRITE setBorderWidth)
    Q_PROPERTY(int    innerPadding  READ innerPadding    WRITE setInnerPadding)
    Q_PROPERTY(int    animationDuration READ animationDuration WRITE setAnimationDuration)
    Q_PROPERTY(bool   textVisible   READ isTextVisible   WRITE setTextVisible)

public:
    enum VisualStyle {
        CheckIconStyle = 0,
        CircleDotStyle,
        SwitchStyle,
        CardStyle,
        MinimalStyle,
        CustomIconStyle
    };
    Q_ENUM(VisualStyle)

    explicit IconCheck(QWidget *parent = nullptr);
    explicit IconCheck(const QIcon &checkedIcon, const QIcon &uncheckedIcon, QWidget *parent = nullptr);
    ~IconCheck() override;

    // ---- 状态管理 (补充 QPushButton 缺失的三态功能) ----
    Qt::CheckState checkState() const;
    void setCheckState(Qt::CheckState state);
    bool isTristate() const;
    void setTristate(bool y = true);
    void setChecked(bool checked); // 重写以联动三态

    // ---- 样式 ----
    VisualStyle visualStyle() const;
    void setVisualStyle(VisualStyle style);

    // ---- 颜色 ----
    QColor checkedColor() const;
    void setCheckedColor(const QColor &c);
    QColor uncheckedColor() const;
    void setUncheckedColor(const QColor &c);
    QColor hoverColor() const;
    void setHoverColor(const QColor &c);
    QColor pressedColor() const;
    void setPressedColor(const QColor &c);
    QColor borderColor() const;
    void setBorderColor(const QColor &c);
    QColor checkMarkColor() const;
    void setCheckMarkColor(const QColor &c);
    QColor disabledColor() const;
    void setDisabledColor(const QColor &c);
    QColor focusColor() const;
    void setFocusColor(const QColor &c);

    // ---- 尺寸/边框 ----
    int borderRadius() const;
    void setBorderRadius(int r);
    int borderWidth() const;
    void setBorderWidth(int w);
    int innerPadding() const;
    void setInnerPadding(int p);

    // ---- 动画 ----
    int animationDuration() const;
    void setAnimationDuration(int ms);

    // ---- 文字 ----
    bool isTextVisible() const;
    void setTextVisible(bool visible);

    // ---- 自定义图标 ----
    void setCustomIcons(const QIcon &checkedIcon, const QIcon &uncheckedIcon, const QIcon &partialIcon = QIcon());
    QIcon checkedIcon() const;
    QIcon uncheckedIcon() const;
    QIcon partialIcon() const;

    // ---- 尺寸提示 ----
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void checkStateChanged(Qt::CheckState state);

protected:
    void paintEvent(QPaintEvent *event) override;
    void enterEvent(QEvent *event) override;
    void leaveEvent(QEvent *event) override;
    void focusInEvent(QFocusEvent *event) override;
    void focusOutEvent(QFocusEvent *event) override;
    void changeEvent(QEvent *event) override;
    void nextCheckState() override; // 重写点击时的状态切换逻辑

private:
    void init();
    qreal progress() const;
    void setProgress(qreal p);
    void startAnimation();

    void drawFocusFrame(QPainter &p, const QRectF &rect);
    void drawCheckIconStyle(QPainter &p, const QRectF &rect);
    void drawCircleDotStyle(QPainter &p, const QRectF &rect);
    void drawSwitchStyle(QPainter &p, const QRectF &rect);
    void drawCardStyle(QPainter &p, const QRectF &rect);
    void drawMinimalStyle(QPainter &p, const QRectF &rect);
    void drawCustomIconStyle(QPainter &p, const QRectF &rect);

    void drawCheckMark(QPainter &p, const QRectF &r, qreal t, const QColor &color);
    void drawPartialMark(QPainter &p, const QRectF &r, qreal t, const QColor &color);

private:
    qreal m_progress = 0.0;
    QPropertyAnimation *m_anim = nullptr;

    Qt::CheckState m_checkState = Qt::Unchecked;
    bool m_tristate = false;

    VisualStyle m_style = CheckIconStyle;

    QColor m_checkedColor   = QColor(0x00, 0x7A, 0xFF); // 高级蓝
    QColor m_uncheckedColor = QColor(0xFF, 0xFF, 0xFF);
    QColor m_hoverColor     = QColor(0, 0, 0, 15);
    QColor m_pressedColor   = QColor(0, 0, 0, 35);
    QColor m_borderColor    = QColor(0xC0, 0xC4, 0xCC);
    QColor m_checkMarkColor = QColor(0xFF, 0xFF, 0xFF);
    QColor m_disabledColor  = QColor(0xE4, 0xE6, 0xEB);
    QColor m_focusColor     = QColor(0x00, 0x7A, 0xFF, 120);

    int m_borderRadius      = 4;
    int m_borderWidth       = 1;
    int m_innerPadding      = 2;
    int m_animationDuration = 200;
    bool m_textVisible      = false;

    QIcon m_checkedIcon;
    QIcon m_uncheckedIcon;
    QIcon m_partialIcon;
};

#endif // ICONCHECK_H
