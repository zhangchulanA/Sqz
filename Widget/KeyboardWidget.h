#ifndef KEYBOARDWIDGET_H
#define KEYBOARDWIDGET_H

#include <QWidget>
#include <QStackedWidget>
#include <QPushButton>
#include <QGridLayout>
#include <QVector>
#include "SqzGlobal.h"


class SQZ_FRAMEWORK_API KeyboardWidget : public QWidget {
    Q_OBJECT
public:
    explicit KeyboardWidget(QWidget *parent = nullptr);

signals:
    // 普通字符输入信号（字母、数字、标点）
    void keyClicked(const QString &text);
    // 退格删除信号（点击 ← 触发）
    void backspaceClicked();
    // 回车确认信号（点击 Enter 触发）
    void enterClicked();

private slots:
    void switchToAlpha();     // 切换到字母
    void switchToNumeric();   // 切换到数字/符号
    void toggleCaps();        // 切换大小写
    void handleButtonClick(); // 处理按键点击

private:
    void setupAlphaKeyboard();
    void setupNumericKeyboard();
    QPushButton* createButton(const QString &text, const QString &objName = "");

    QStackedWidget *stackedWidget;
    QWidget *alphaPage;
    QWidget *numericPage;
    bool isCapsLock = false;

    QPushButton *capsBtnPtr = nullptr; // 保存 Caps 键指针用于高亮
    QVector<QPushButton*> letterButtons;
};

#endif
