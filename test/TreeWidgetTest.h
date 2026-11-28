#ifndef TREEWIDGETTEST_H
#define TREEWIDGETTEST_H

#include <QMainWindow>
#include <QList>

class TreeWidget;
class TreeNodeData;
class QPlainTextEdit;
class QSpinBox;
class QPushButton;
class QLabel;

/**
 * TreeWidgetTest —— 独立演示窗口，覆盖以下场景：
 *  - 有图标 + 有勾选框
 *  - 无图标 + 有勾选框
 *  - 无图标 + 无勾选框（isCheckable = false）
 *  - 多层级父子勾选联动（含半选态）
 *  - 一键全选 / 全不选（递归到所有层级）
 *  - 获取全部节点属性 / 勾选节点
 *  - JSON / XML 双向编辑
 *  - 样式动态调整
 */
class TreeWidgetTest : public QMainWindow
{
    Q_OBJECT
public:
    explicit TreeWidgetTest(QWidget *parent = nullptr);
    ~TreeWidgetTest() override;

private slots:
    void loadJsonFromEditor();
    void saveJsonToEditor();
    void loadXmlFromEditor();
    void saveXmlToEditor();
    void showAllNodes();
    void showCheckedNodes();
    void applyStylePanel();
    void pickSelectedColor();
    void pickHoverColor();
    void pickCheckColor();

private:
    void buildDemoData();
    void buildUi();

    TreeWidget     *m_tree        = nullptr;
    QPlainTextEdit *m_jsonEdit    = nullptr;
    QPlainTextEdit *m_xmlEdit     = nullptr;
    QPushButton    *m_selectedBtn = nullptr;
    QPushButton    *m_hoverBtn    = nullptr;
    QPushButton    *m_checkBtn    = nullptr;
    QSpinBox       *m_rowHeight   = nullptr;
    QSpinBox       *m_iconSize    = nullptr;
    QLabel         *m_status      = nullptr;

    QList<TreeNodeData *> m_roots;
};

#endif // TREEWIDGETTEST_H
