// MenuBar.h - 底部多级菜单栏组件 (Qt 5.12)
// 手动几何布局：无布局管理器，间距精确控制
// 样式只影响视觉，不影响间距

#pragma once

#include <QWidget>
#include <QPushButton>
#include <QList>
#include <QTimer>
#include <QPointer>
#include <QStyle>
#include <functional>
#include <QDebug>
#include <QMap>
#include <QMargins>
#include <SqzGlobal.h>

class MenuButton;
class MenuBar;
// ============================ 枚举 ============================
enum class SQZ_FRAMEWORK_API BtnState {
    Of,       // 普通（暗）
    On,       // 常亮（亮）
    Bk        // 瞬时闪烁
};

// ============================ MenuNode ============================
class SQZ_FRAMEWORK_API MenuNode {
public:

    using MenuCallback = std::function<void(MenuButton*)>;

    explicit MenuNode(const QString& text,
                      BtnState state = BtnState::Of,
                      MenuCallback callback = nullptr,          // ← 原为 std::function<void()>
                      const QList<MenuNode*>& children = {},
                      int order = -1,
                      bool isBack = false,
                      bool exclusive = true);

    QString text;
    BtnState state;
    MenuCallback callback;                                      // ← 类型改变
    QList<MenuNode*> children;
    int order;
    bool isBack;
    bool exclusive;
};

// ============================ MenuButton ============================
class SQZ_FRAMEWORK_API MenuButton : public QPushButton {
    Q_OBJECT
public:
    // 构造函数增加 MenuBar* 参数，供便捷方法回调 MenuBar
    explicit MenuButton(MenuNode* node, MenuBar* bar, QWidget* parent = nullptr);
    MenuNode* node() const;

    // ===== 新增：回调里直接操作按钮/节点的便捷方法 =====
    // 获取当前状态（来自节点，实时）
    BtnState state() const;

    // 设置状态：同步节点数据 + 按钮样式 + MenuBar 的 m_currentOn
    void setNodeState(BtnState s);

    // 设置文本：同步节点数据和按钮显示
    void setNodeText(const QString& t);

private:
    MenuNode* m_node = nullptr;
    MenuBar*  m_bar  = nullptr;   // 新增：回指 MenuBar，用于调用其同步逻辑
};

// ============================ MenuEngine ============================
class SQZ_FRAMEWORK_API MenuEngine : public QObject {
    Q_OBJECT
public:
    explicit MenuEngine(QObject* parent = nullptr);
    ~MenuEngine();

    void setRoot(MenuNode* root);
    void enter(MenuNode* node);
    void back();
    void reset();
    QList<MenuNode*> currentPath() const;
    QList<MenuNode*> getCurrentNodes() const;
    void triggerNode(MenuNode* node);

signals:
    void pathChanged(const QList<MenuNode*>& path);

private:
    void clearNode(MenuNode* node);
    MenuNode* m_root = nullptr;
    QList<MenuNode*> m_currentPath;
};

// ============================ MenuBar (手动布局) ============================
class SQZ_FRAMEWORK_API MenuBar : public QWidget {
    Q_OBJECT
public:
    explicit MenuBar(QWidget* parent = nullptr);
    ~MenuBar();

    // ===== 引擎绑定 =====
    void setEngine(MenuEngine* engine);

    // ===== 布局配置 =====
    void setMaxCount(int count);                          // 每级最大按钮数
    void setBarHeight(int height);                        // 菜单栏高度
    void setButtonFixedWidth(int width);                  // 按钮固定宽度
    void setSpacing(int spacing);                         // 按钮间距
    void setMargins(int left, int top, int right, int bottom); // 边距

    // ===== 状态管理 =====
    void setNodeState(MenuNode* node, BtnState newState); // 设置节点状态（Of/On）

    // ===== 按钮查询 =====
    QList<MenuButton*> getButtons() const;                // 获取所有按钮
    MenuButton* getBtn(MenuNode* node) const;             // 根据节点获取按钮
    MenuButton* getBtn(const QString& text) const;        // 根据文本获取按钮

    // ===== 按钮操作 =====
    void setText(MenuButton* btn, const QString& newText); // 修改按钮文本（同步节点）
    void setText(MenuNode* node, const QString& newText);  // 通过节点修改文本
    void toggleState(MenuButton* btn);                     // 切换 Of ↔ On
    QString getStateStr(MenuButton* btn) const;            // 获取状态字符串
    BtnState getState(MenuButton* btn) const;              // 获取状态枚举

    BtnState getState(const QString& text) const;               // 获取状态枚举
    // ===== 触发执行（带视觉反馈） =====
    void trigger(MenuNode* node);                          // 带视觉反馈触发节点

protected:
    void resizeEvent(QResizeEvent* event) override;

private slots:
    void onPathChanged(const QList<MenuNode*>& path);
    void onButtonClicked(MenuButton* btn);

private:
    // ----- 控件管理 -----
    void clearWidgets();
    MenuButton* createButton(MenuNode* node);

    // ----- 布局计算 -----
    void updateLayout();

    // ----- 样式更新 -----
    void updateAllStyles();
    void updateStyle(MenuButton* btn);
    void flash(MenuButton* btn);
    void simulateClick(MenuButton* btn);
    QString stateToString(BtnState state) const;

    // ----- 辅助 -----
    QList<MenuNode*> getCurrentNodes() const;
    void rebuild();

    // ----- 成员变量 -----
    MenuEngine* m_engine = nullptr;
    QList<QWidget*> m_widgets;          // 所有子控件（按钮或占位）
    MenuButton* m_currentOn = nullptr;
    int m_maxCount = 6;
    int m_buttonFixedWidth = 100;
    int m_spacing = 0;
    QMargins m_margins;
};


