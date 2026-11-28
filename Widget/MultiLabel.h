#ifndef MULTILABEL_H
#define MULTILABEL_H

#include <QLabel>
#include <QPixmap>
#include <QTimer>
#include <QColor>

class MultiLabel : public QLabel
{
    Q_OBJECT

public:
    enum DisplayMode {
        TextOnly,          // 仅文字
        PixmapOnly,        // 仅图片
        PixmapWithText     // 图片在上，文字在下
    };
    Q_ENUM(DisplayMode)

    explicit MultiLabel(QWidget *parent = nullptr);
    explicit MultiLabel(const QString &text, QWidget *parent = nullptr);
    ~MultiLabel() override;

    // ---- 内容设置 ----
    void setText(const QString &text);
    void setPixmap(const QPixmap &pixmap);
    void setDisplayMode(DisplayMode mode);
    DisplayMode displayMode() const { return m_mode; }

    // ---- 图片行为 ----
    void setPixmapScalingEnabled(bool enabled);
    void setSpacing(int px);

    // ---- 闪烁（仅 PixmapOnly 模式有效）----
    void setBlinkEnabled(bool enabled);
    void setBlinkInterval(int msec);
    bool isBlinkEnabled() const;

    // ---- 自绘文字样式 ----
    void setTextColor(const QColor &color);
    QColor textColor() const { return m_textColor; }

    // ---- 点击切换状态 ----
    void setChecked(bool checked);
    bool isChecked() const { return m_checked; }

    // ---- 尺寸 ----
    QSize sizeHint() const override;
    int heightForWidth(int w) const override;

signals:
    void clicked();
    void toggled(bool checked);

protected:
    void paintEvent(QPaintEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;

private slots:
    void onBlinkTimeout();

private:
    void init(); // ★ 已补齐声明
    void drawPixmapOnly(QPainter &painter);
    void drawPixmapWithText(QPainter &painter);

    DisplayMode m_mode = TextOnly;
    QPixmap     m_pixmap;
    bool        m_pixmapScaling = true;
    int         m_spacing = 2; // ★ 默认间距调小
    QColor      m_textColor = Qt::black;

    QTimer     *m_blinkTimer = nullptr;
    bool        m_blinkVisible = true;
    bool        m_blinkEnabled = false;

    bool        m_checked = false; // ★ 点击切换状态
};

#endif // MULTILABEL_H
