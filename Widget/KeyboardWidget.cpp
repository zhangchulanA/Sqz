#include "KeyboardWidget.h"
#include <QVBoxLayout>
#include <QStyle>
#include <QVariant>
KeyboardWidget::KeyboardWidget(QWidget *parent) : QWidget(parent) {
    // 设置整体背景为黑色，配合1px间隙形成网格线
    this->setStyleSheet("QWidget { background-color: #000000; }");

    stackedWidget = new QStackedWidget(this);
    QVBoxLayout *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->addWidget(stackedWidget);

    alphaPage = new QWidget();
    numericPage = new QWidget();

    setupAlphaKeyboard();
    setupNumericKeyboard();

    stackedWidget->addWidget(alphaPage);
    stackedWidget->addWidget(numericPage);
}

QPushButton* KeyboardWidget::createButton(const QString &text, const QString &objName) {
    QPushButton *btn = new QPushButton(text);
    btn->setObjectName(objName);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 全局按键样式
    btn->setStyleSheet(
        "QPushButton {"
        "  background-color: #F0F0F0;"
        "  border: none;"
        "  color: #333333;"
        "  font-size: 18px;"
        "}"
        "QPushButton:pressed {"
        "  background-color: #D0D0D0;"
        "}"
    );

    if (objName == "funcBtn") {
        btn->setStyleSheet(btn->styleSheet().replace("#F0F0F0", "#E0E0E0"));
    }

    connect(btn, &QPushButton::clicked, this, &KeyboardWidget::handleButtonClick);
    return btn;
}

void KeyboardWidget::setupAlphaKeyboard() {
    QGridLayout *layout = new QGridLayout(alphaPage);
    layout->setSpacing(1); // 1px的黑线间隙
    layout->setContentsMargins(1, 1, 1, 1);

    // 第一行
    QStringList row1 = {"q","w","e","r","t","y","u","i","o","p"};
    for (int i = 0; i < row1.size(); ++i) {
        QPushButton *btn = createButton(row1[i]);
        letterButtons.append(btn);
        layout->addWidget(btn, 0, i);
    }

    // 第二行
    QStringList row2 = {"a","s","d","f","g","h","j","k","l"};
    for (int i = 0; i < row2.size(); ++i) {
        QPushButton *btn = createButton(row2[i]);
        letterButtons.append(btn);
        layout->addWidget(btn, 1, i);
    }

    // 第三行
    capsBtnPtr = createButton("Caps", "funcBtn");
    // 重点：给 Caps 键赋予一个独立的ObjectName，方便QSS单独控制高亮
    capsBtnPtr->setObjectName("capsBtn");
    // 补充 Caps 键的专属样式 (按下和激活状态)
    capsBtnPtr->setStyleSheet(
        "QPushButton { background-color: #E0E0E0; border: none; color: #333333; font-size: 18px; }"
        "QPushButton:pressed { background-color: #C0C0C0; }"
        "QPushButton[active='true'] { background-color: #FFFFFF; color: #000000; font-weight: bold; }" // 大写激活时变白加粗
    );
    connect(capsBtnPtr, &QPushButton::clicked, this, &KeyboardWidget::toggleCaps);
    layout->addWidget(capsBtnPtr, 2, 0, 1, 2); // 占2列

    QStringList row3 = {"z","x","c","v","b","n","m"};
    for (int i = 0; i < row3.size(); ++i) {
        QPushButton *btn = createButton(row3[i]);
        letterButtons.append(btn);
        layout->addWidget(btn, 2, i + 2);
    }

    QPushButton *backspaceBtn = createButton("←", "funcBtn");
    layout->addWidget(backspaceBtn, 2, 9, 1, 1);

    // 第四行
    QPushButton *numBtn = createButton("?123", "funcBtn");
    connect(numBtn, &QPushButton::clicked, this, &KeyboardWidget::switchToNumeric);
    layout->addWidget(numBtn, 3, 0, 1, 2); // 占2列

    layout->addWidget(createButton(","), 3, 2);
    layout->addWidget(createButton("."), 3, 3);

    QPushButton *spaceBtn = createButton(" ");
    layout->addWidget(spaceBtn, 3, 4, 1, 4); // 空格占4列

    layout->addWidget(createButton("?"), 3, 8);

    QPushButton *enterBtn = createButton("Enter", "funcBtn");
    layout->addWidget(enterBtn, 3, 9, 1, 1);

    for(int i=0; i<10; ++i) layout->setColumnStretch(i, 1);
}

void KeyboardWidget::setupNumericKeyboard() {
    QGridLayout *layout = new QGridLayout(numericPage);
    layout->setSpacing(1);
    layout->setContentsMargins(1, 1, 1, 1);

    // 第一行
    QStringList row1 = {"1","2","3","4","5","6","7","8","9","0"};
    for (int i = 0; i < row1.size(); ++i) {
        layout->addWidget(createButton(row1[i]), 0, i);
    }

    // 第二行
    QStringList row2 = {"-","/",":",";","(",")","¥","@","\"","'"};
    for (int i = 0; i < row2.size(); ++i) {
        layout->addWidget(createButton(row2[i]), 1, i);
    }

    // 第三行 (优化点：8个按键完美居中，均分10列)
    // 思路：第0列和第9列设置为空占位符，中间8列放按键
    layout->addWidget(new QWidget(), 2, 0); // 左侧黑线占位
    QStringList row3 = {".",",","?","!","[","]","{","}"};
    for (int i = 0; i < row3.size(); ++i) {
        layout->addWidget(createButton(row3[i]), 2, i + 1); // 放在 1~8 列
    }
    layout->addWidget(new QWidget(), 2, 9); // 右侧黑线占位

    // 第四行
    QPushButton *abcBtn = createButton("ABC", "funcBtn");
    connect(abcBtn, &QPushButton::clicked, this, &KeyboardWidget::switchToAlpha);
    layout->addWidget(abcBtn, 3, 0, 1, 2);

    layout->addWidget(createButton(","), 3, 2);
    layout->addWidget(createButton("."), 3, 3);

    QPushButton *spaceBtn = createButton(" ");
    layout->addWidget(spaceBtn, 3, 4, 1, 4);

    layout->addWidget(createButton("?"), 3, 8);

    QPushButton *enterBtn = createButton("Enter", "funcBtn");
    layout->addWidget(enterBtn, 3, 9, 1, 1);

    for(int i=0; i<10; ++i) layout->setColumnStretch(i, 1);
}

void KeyboardWidget::switchToAlpha() { stackedWidget->setCurrentWidget(alphaPage); }
void KeyboardWidget::switchToNumeric() { stackedWidget->setCurrentWidget(numericPage); }

// 优化点：Caps切换及高亮效果
void KeyboardWidget::toggleCaps() {
    isCapsLock = !isCapsLock;

       // 1. 改变字母大小写
       for (QPushButton *btn : letterButtons) {
           if (isCapsLock) {
               btn->setText(btn->text().toUpper());
           } else {
               btn->setText(btn->text().toLower());
           }
       }

       // 2. 改变 Caps 按钮的高亮状态 (利用动态属性 active)
       // 【修复】显式使用 QVariant 进行包装，解决 const QVariant 报错
       capsBtnPtr->setProperty("active", QVariant(isCapsLock));

       // 属性改变后，必须手动刷新样式表才能生效
       capsBtnPtr->style()->unpolish(capsBtnPtr);
       capsBtnPtr->style()->polish(capsBtnPtr);
}

// 处理点击并发射对应的信号
void KeyboardWidget::handleButtonClick() {
    QPushButton *btn = qobject_cast<QPushButton*>(sender());
    if (!btn) return;

    QString text = btn->text();

    // 拦截功能键，发射特定的信号
    if (text == "Caps" || text == "?123" || text == "ABC") {
        return; // 这些键已经在各自 connect 中处理了逻辑，这里直接忽略
    }
    else if (text == "←") {
        emit backspaceClicked(); // 发射删除信号
    }
    else if (text == "Enter") {
        emit enterClicked();     // 发射回车信号
    }
    else {
        // 普通字符和空格
        emit keyClicked(text);
    }
}
