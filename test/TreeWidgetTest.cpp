#include "TreeWidgetTest.h"
#include "TreeWidget.h"

#include <QWidget>
#include <QSplitter>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTabWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QLabel>
#include <QColorDialog>
#include <QToolBar>
#include <QStatusBar>
#include <QDir>
#include <QPainter>
#include <QJsonDocument>
#include <QJsonArray>
#include <QDebug>
/* 生成一张演示图标 */
static QString createDemoIcon(const QString &name, const QColor &color, int size)
{
    QPixmap pm(size, size);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(color);
    p.setPen(Qt::NoPen);
    p.drawEllipse(2, 2, size - 4, size - 4);
    p.setPen(Qt::white);
    QFont f = p.font();
    f.setBold(true);
    f.setPixelSize(size / 2);
    p.setFont(f);
    p.drawText(pm.rect(), Qt::AlignCenter, name);
    p.end();
    const QString path = QDir(QDir::tempPath())
                             .filePath(QStringLiteral("treedemo_%1_%2.png").arg(name).arg(size));
    pm.save(path);
    return path;
}

TreeWidgetTest::TreeWidgetTest(QWidget *parent) : QMainWindow(parent)
{
//    buildDemoData();
    buildUi();

    // 加载
    if (!m_tree->loadJsonFile("/home/sqz/桌面/1/sqz/build-Sqz-Desktop_Qt_5_12_9_GCC_64bit-Debug/1.json"))
        qWarning() << "加载失败:" << m_tree->lastError();
    m_tree->setNodes(m_roots);
    m_tree->expandAll();
    m_jsonEdit->setPlainText(m_tree->jsonData());
    m_xmlEdit->setPlainText(m_tree->xmlData());
}

TreeWidgetTest::~TreeWidgetTest()
{
    qDeleteAll(m_roots);
    m_roots.clear();
}

void TreeWidgetTest::buildDemoData()
{
    auto makeNode = [](const QString &text, int id, const QString &type,
                       const QString &icon, const QVariantMap &data,
                       bool checkable = true, Qt::CheckState cs = Qt::Unchecked) {
        auto *n = new TreeNodeData(text);
        n->setId(id);
        n->setType(type);
        n->setIconPath(icon);
        n->setCustomData(data);
        n->setCheckable(checkable);
        n->setCheckState(static_cast<int>(cs));
        return n;
    };

    const QString icoDir  = createDemoIcon("D", QColor(240, 160, 60), 16);
    const QString icoImg  = createDemoIcon("I", QColor(80, 170, 230), 32);
    const QString icoFile = createDemoIcon("F", QColor(120, 200, 120), 24);

    // ============ 根 1：有图标 + 有勾选框（三层） ============
    auto *proj = makeNode(QStringLiteral("项目[图标+勾选框]"), 1, QStringLiteral("folder"), icoDir,
                          {{QStringLiteral("desc"), QStringLiteral("根节点")},
                           {QStringLiteral("priority"), 5}});

    auto *src = makeNode(QStringLiteral("src"), 2, QStringLiteral("folder"), icoDir,
                         {{QStringLiteral("desc"), QStringLiteral("源代码")}});
    src->appendChild(makeNode(QStringLiteral("main.cpp"),   3, QStringLiteral("file"), icoFile,
                              {{QStringLiteral("lines"), 120}}));
    src->appendChild(makeNode(QStringLiteral("widget.cpp"), 4, QStringLiteral("file"), icoFile,
                              {{QStringLiteral("lines"), 340}}));

    auto *res = makeNode(QStringLiteral("res"), 5, QStringLiteral("folder"), icoDir, {});
    res->appendChild(makeNode(QStringLiteral("logo.png"), 6, QStringLiteral("image"), icoImg,
                              {{QStringLiteral("width"), 256}, {QStringLiteral("height"), 256}}));

    proj->appendChild(src);
    proj->appendChild(res);

    // ============ 根 2：无图标 + 有勾选框（演示无图片场景） ============
    auto *noIconGroup = makeNode(QStringLiteral("无图标分组[有勾选框]"), 20,
                                 QStringLiteral("group"), QString(), {});
    noIconGroup->appendChild(makeNode(QStringLiteral("普通节点 A"), 21, QStringLiteral("item"),
                                      QString(), {{QStringLiteral("tag"), QStringLiteral("A")}}));
    noIconGroup->appendChild(makeNode(QStringLiteral("普通节点 B"), 22, QStringLiteral("item"),
                                      QString(), {{QStringLiteral("tag"), QStringLiteral("B")}}));
    auto *subGroup = makeNode(QStringLiteral("子分组"), 23, QStringLiteral("group"), QString(), {});
    subGroup->appendChild(makeNode(QStringLiteral("深层节点 C"), 24, QStringLiteral("item"), QString(), {}));
    subGroup->appendChild(makeNode(QStringLiteral("深层节点 D"), 25, QStringLiteral("item"), QString(), {}));
    noIconGroup->appendChild(subGroup);

    // ============ 根 3：无图标 + 无勾选框（纯展示） ============
    auto *info = makeNode(QStringLiteral("只展示[无勾选框]"), 30, QStringLiteral("info"),
                          QString(), {}, /*checkable*/ false);
    info->appendChild(makeNode(QStringLiteral("静态信息 1"), 31, QStringLiteral("info"),
                               QString(), {}, false));
    info->appendChild(makeNode(QStringLiteral("静态信息 2"), 32, QStringLiteral("info"),
                               QString(), {}, false));

    // ============ 根 4：混合——父有勾选框，子部分无 ============
    auto *mixed = makeNode(QStringLiteral("混合勾选分组"), 40, QStringLiteral("group"), icoDir, {});
    mixed->appendChild(makeNode(QStringLiteral("可勾选子项 1"), 41, QStringLiteral("item"),
                                QString(), {}, true, Qt::Checked));
    mixed->appendChild(makeNode(QStringLiteral("可勾选子项 2"), 42, QStringLiteral("item"),
                                QString(), {}, true, Qt::Checked));
    mixed->appendChild(makeNode(QStringLiteral("不可勾选子项"), 43, QStringLiteral("info"),
                                QString(), {}, false));

    m_roots.append(proj);
    m_roots.append(noIconGroup);
    m_roots.append(info);
    m_roots.append(mixed);
}

void TreeWidgetTest::buildUi()
{
    setWindowTitle(QStringLiteral("TreeWidget 综合演示"));
    resize(1280, 760);

    auto *tb = addToolBar(QStringLiteral("操作"));
    tb->addAction(QStringLiteral("从 JSON 载入"), this, &TreeWidgetTest::loadJsonFromEditor);
    tb->addAction(QStringLiteral("保存为 JSON"), this, &TreeWidgetTest::saveJsonToEditor);
    tb->addSeparator();
    tb->addAction(QStringLiteral("从 XML 载入"),  this, &TreeWidgetTest::loadXmlFromEditor);
    tb->addAction(QStringLiteral("保存为 XML"),  this, &TreeWidgetTest::saveXmlToEditor);
    tb->addSeparator();
    tb->addAction(QStringLiteral("全选"),   this, [this] { m_tree->checkAll(); });
    tb->addAction(QStringLiteral("全不选"), this, [this] { m_tree->uncheckAll(); });
    tb->addSeparator();
    tb->addAction(QStringLiteral("获取全部节点"), this, &TreeWidgetTest::showAllNodes);
    tb->addAction(QStringLiteral("获取勾选项"),   this, &TreeWidgetTest::showCheckedNodes);

    m_tree = new TreeWidget(this);

    auto *tab = new QTabWidget(this);
    m_jsonEdit = new QPlainTextEdit(tab);
    m_xmlEdit  = new QPlainTextEdit(tab);
    tab->addTab(m_jsonEdit, QStringLiteral("JSON"));
    tab->addTab(m_xmlEdit,  QStringLiteral("XML"));

    auto *styleWidget = new QWidget(tab);
    auto *styleLayout = new QVBoxLayout(styleWidget);

    m_selectedBtn = new QPushButton(QStringLiteral("选中背景色"), styleWidget);
    m_hoverBtn    = new QPushButton(QStringLiteral("悬浮背景色"), styleWidget);
    m_checkBtn    = new QPushButton(QStringLiteral("勾选颜色"),   styleWidget);
    m_rowHeight   = new QSpinBox(styleWidget);
    m_iconSize    = new QSpinBox(styleWidget);

    m_rowHeight->setRange(20, 80); m_rowHeight->setValue(28);
    m_iconSize->setRange(12, 64);  m_iconSize->setValue(20);

    connect(m_selectedBtn, &QPushButton::clicked, this, &TreeWidgetTest::pickSelectedColor);
    connect(m_hoverBtn,    &QPushButton::clicked, this, &TreeWidgetTest::pickHoverColor);
    connect(m_checkBtn,    &QPushButton::clicked, this, &TreeWidgetTest::pickCheckColor);
    connect(m_rowHeight, QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TreeWidgetTest::applyStylePanel);
    connect(m_iconSize,  QOverload<int>::of(&QSpinBox::valueChanged),
            this, &TreeWidgetTest::applyStylePanel);

    styleLayout->addWidget(m_selectedBtn);
    styleLayout->addWidget(m_hoverBtn);
    styleLayout->addWidget(m_checkBtn);
    styleLayout->addWidget(new QLabel(QStringLiteral("行高"), styleWidget));
    styleLayout->addWidget(m_rowHeight);
    styleLayout->addWidget(new QLabel(QStringLiteral("图标大小"), styleWidget));
    styleLayout->addWidget(m_iconSize);
    styleLayout->addStretch();
    tab->addTab(styleWidget, QStringLiteral("样式"));

    auto *splitter = new QSplitter(Qt::Horizontal, this);
    splitter->addWidget(m_tree);
    splitter->addWidget(tab);
    splitter->setStretchFactor(0, 3);
    splitter->setStretchFactor(1, 2);
    setCentralWidget(splitter);

    m_status = new QLabel(QStringLiteral("就绪"), this);
    statusBar()->addWidget(m_status);

    connect(m_tree, &TreeWidget::jsonDataChanged, this, [this] {
        m_jsonEdit->setPlainText(m_tree->jsonData());
        m_xmlEdit->setPlainText(m_tree->xmlData());
    });
    connect(m_tree->model(), &TreeModel::checkStateChanged, this, [this] {
        // 勾选变化时刷新状态提示
        const QList<TreeNodeData *> list = m_tree->checkedNodes();
        QStringList names;
        for (TreeNodeData *n : list) names << n->text();
        m_status->setText(QStringLiteral("勾选(%1)：%2")
                              .arg(list.size()).arg(names.join(QStringLiteral(", "))));
        qDeleteAll(list);
    });
}

void TreeWidgetTest::loadJsonFromEditor()
{
    m_status->setText(m_tree->model()->loadJson(m_jsonEdit->toPlainText().toUtf8())
                          ? QStringLiteral("JSON 载入成功") : QStringLiteral("JSON 载入失败"));
}
void TreeWidgetTest::saveJsonToEditor()
{
    m_jsonEdit->setPlainText(m_tree->jsonData());
    m_status->setText(QStringLiteral("已导出 JSON"));
}
void TreeWidgetTest::loadXmlFromEditor()
{
    m_status->setText(m_tree->model()->loadXml(m_xmlEdit->toPlainText().toUtf8())
                          ? QStringLiteral("XML 载入成功") : QStringLiteral("XML 载入失败"));
}
void TreeWidgetTest::saveXmlToEditor()
{
    m_xmlEdit->setPlainText(m_tree->xmlData());
    m_status->setText(QStringLiteral("已导出 XML"));
}
void TreeWidgetTest::showAllNodes()
{
    const QVariantList list = m_tree->allNodesData();
    QJsonArray arr;
    for (const QVariant &v : list)
        arr.append(QJsonObject::fromVariantMap(v.toMap()));
    m_status->setText(QStringLiteral("全部节点数：%1").arg(list.size()));
    m_jsonEdit->setPlainText(QString::fromUtf8(QJsonDocument(arr).toJson(QJsonDocument::Indented)));
}
void TreeWidgetTest::showCheckedNodes()
{
    const QList<TreeNodeData *> list = m_tree->checkedNodes();
    QStringList names;
    for (TreeNodeData *n : list) names << n->text();
    m_status->setText(QStringLiteral("勾选项(%1)：%2")
                          .arg(list.size()).arg(names.join(QStringLiteral(", "))));
    qDeleteAll(list);
}
void TreeWidgetTest::applyStylePanel()
{
    QVariantMap m = m_tree->styleMap();
    m.insert(QStringLiteral("rowHeight"), m_rowHeight->value());
    m.insert(QStringLiteral("iconSize"),  m_iconSize->value());
    m_tree->setStyleMap(m);
}
void TreeWidgetTest::pickSelectedColor()
{
    const QColor c = QColorDialog::getColor(m_tree->style()->selectedColor(), this,
                                            QStringLiteral("选中背景色"),
                                            QColorDialog::ShowAlphaChannel);
    if (!c.isValid()) return;
    m_selectedBtn->setStyleSheet(QStringLiteral("background:%1").arg(c.name()));
    QVariantMap m = m_tree->styleMap();
    m.insert(QStringLiteral("selectedColor"), c.name(QColor::HexArgb));
    m_tree->setStyleMap(m);
}
void TreeWidgetTest::pickHoverColor()
{
    const QColor c = QColorDialog::getColor(m_tree->style()->hoverColor(), this,
                                            QStringLiteral("悬浮背景色"),
                                            QColorDialog::ShowAlphaChannel);
    if (!c.isValid()) return;
    m_hoverBtn->setStyleSheet(QStringLiteral("background:%1").arg(c.name()));
    QVariantMap m = m_tree->styleMap();
    m.insert(QStringLiteral("hoverColor"), c.name(QColor::HexArgb));
    m_tree->setStyleMap(m);
}
void TreeWidgetTest::pickCheckColor()
{
    const QColor c = QColorDialog::getColor(m_tree->style()->checkColor(), this,
                                            QStringLiteral("勾选颜色"));
    if (!c.isValid()) return;
    m_checkBtn->setStyleSheet(QStringLiteral("background:%1").arg(c.name()));
    QVariantMap m = m_tree->styleMap();
    m.insert(QStringLiteral("checkColor"), c.name(QColor::HexArgb));
    m_tree->setStyleMap(m);
}
