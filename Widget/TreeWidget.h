#ifndef TREEWIDGET_H
#define TREEWIDGET_H

#include <QObject>
#include <QVariantMap>
#include <QVariantList>
#include <QList>
#include <QColor>
#include <QString>
#include <QJsonObject>
#include <QDomDocument>
#include <QDomElement>
#include <QStandardItemModel>
#include <QStyledItemDelegate>
#include <QTreeView>

// =====================================================================
//  TreeNodeData —— 单节点数据（Q_PROPERTY 注册，一键读写）
// =====================================================================
class TreeNodeData : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString     text       READ text       WRITE setText       NOTIFY dataChanged)
    Q_PROPERTY(QString     iconPath   READ iconPath   WRITE setIconPath   NOTIFY dataChanged)
    Q_PROPERTY(int         checkState READ checkState WRITE setCheckState NOTIFY dataChanged)
    Q_PROPERTY(bool        checkable  READ isCheckable WRITE setCheckable NOTIFY dataChanged)
    Q_PROPERTY(bool        editable   READ isEditable WRITE setEditable   NOTIFY dataChanged)
    Q_PROPERTY(int         id         READ id         WRITE setId         NOTIFY dataChanged)
    Q_PROPERTY(QString     type       READ type       WRITE setType       NOTIFY dataChanged)
    Q_PROPERTY(QVariantMap customData READ customData WRITE setCustomData NOTIFY dataChanged)
public:
    explicit TreeNodeData(QObject *parent = nullptr);
    explicit TreeNodeData(const QString &text, QObject *parent = nullptr);
    ~TreeNodeData() override;

    // ---- 基础属性 ----
    QString text() const;                void setText(const QString &v);       // 显示文本
    QString iconPath() const;            void setIconPath(const QString &v);   // 图标路径（空表示无图标）
    int     checkState() const;          void setCheckState(int v);            // 0=未选 1=半选 2=选中
    bool    isCheckable() const;         void setCheckable(bool v);            // 是否显示勾选框
    bool    isEditable() const;          void setEditable(bool v);             // 是否允许双击编辑
    int     id() const;                  void setId(int v);                    // 业务 ID（隐藏）
    QString type() const;                void setType(const QString &v);       // 业务类型（隐藏）
    QVariantMap customData() const;      void setCustomData(const QVariantMap &v); // 任意自定义数据（隐藏）

    // ---- 子节点 ----
    QList<TreeNodeData *> children() const;        // 直接子节点列表
    void appendChild(TreeNodeData *child);         // 追加子节点（接管所有权）
    void removeChild(TreeNodeData *child);         // 移除子节点（放弃所有权）
    TreeNodeData *childAt(int row) const;          // 第 row 个子节点，越界返回 nullptr
    TreeNodeData *parentNode() const;              // 父节点，根返回 nullptr
    int row() const;                               // 在父节点中的行号

    // ---- 一键读写 ----
    QVariantMap toPropertyMap() const;             // 导出全部 Q_PROPERTY（不含 children）
    void        setPropertyMap(const QVariantMap &map); // 批量设置 Q_PROPERTY
    QVariantMap toVariantMap() const;              // 导出全部（含 children）
    void        setVariantMap(const QVariantMap &map);

    // ---- 序列化 ----
    QJsonObject toJson() const;
    void        setJson(const QJsonObject &obj);
    void        writeXml(QDomDocument &doc, QDomElement &parentElem) const;
    void        readXml(const QDomElement &elem);

signals:
    void dataChanged();

private:
    QString     m_text;
    QString     m_iconPath;
    int         m_checkState = 0;
    bool        m_checkable  = true;
    bool        m_editable   = true;
    int         m_id         = -1;
    QString     m_type;
    QVariantMap m_customData;
    QList<TreeNodeData *> m_children;
};

// =====================================================================
//  TreeStyle —— 全部外观样式（Q_PROPERTY 注册，一键读写）
// =====================================================================
class TreeStyle : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QColor  backgroundColor   READ backgroundColor   WRITE setBackgroundColor   NOTIFY styleChanged)
    Q_PROPERTY(QColor  selectedColor     READ selectedColor     WRITE setSelectedColor     NOTIFY styleChanged)
    Q_PROPERTY(QColor  hoverColor        READ hoverColor        WRITE setHoverColor        NOTIFY styleChanged)
    Q_PROPERTY(QColor  textColor         READ textColor         WRITE setTextColor         NOTIFY styleChanged)
    Q_PROPERTY(QColor  selectedTextColor READ selectedTextColor WRITE setSelectedTextColor NOTIFY styleChanged)
    Q_PROPERTY(QColor  checkColor        READ checkColor        WRITE setCheckColor        NOTIFY styleChanged)
    Q_PROPERTY(QColor  checkBorderColor  READ checkBorderColor  WRITE setCheckBorderColor  NOTIFY styleChanged)
    Q_PROPERTY(int     borderRadius      READ borderRadius      WRITE setBorderRadius      NOTIFY styleChanged)
    Q_PROPERTY(int     rowHeight         READ rowHeight         WRITE setRowHeight         NOTIFY styleChanged)
    Q_PROPERTY(int     iconSize          READ iconSize          WRITE setIconSize          NOTIFY styleChanged)
    Q_PROPERTY(int     indent            READ indent            WRITE setIndent            NOTIFY styleChanged)
    Q_PROPERTY(int     checkBoxSize      READ checkBoxSize      WRITE setCheckBoxSize      NOTIFY styleChanged)
    Q_PROPERTY(int     fontSize          READ fontSize          WRITE setFontSize          NOTIFY styleChanged)
    Q_PROPERTY(QString checkedIcon       READ checkedIcon       WRITE setCheckedIcon       NOTIFY styleChanged)
    Q_PROPERTY(QString uncheckedIcon     READ uncheckedIcon     WRITE setUncheckedIcon     NOTIFY styleChanged)
    Q_PROPERTY(QString partialIcon       READ partialIcon       WRITE setPartialIcon       NOTIFY styleChanged)
public:
    explicit TreeStyle(QObject *parent = nullptr);

    // ---- 颜色 ----
    QColor backgroundColor() const;    void setBackgroundColor(const QColor &c);   // 普通行背景
    QColor selectedColor() const;      void setSelectedColor(const QColor &c);     // 选中行背景
    QColor hoverColor() const;         void setHoverColor(const QColor &c);        // 悬浮行背景
    QColor textColor() const;          void setTextColor(const QColor &c);         // 普通文本颜色
    QColor selectedTextColor() const;  void setSelectedTextColor(const QColor &c); // 选中文本颜色
    QColor checkColor() const;         void setCheckColor(const QColor &c);        // 勾选框填充色（选中/半选）
    QColor checkBorderColor() const;   void setCheckBorderColor(const QColor &c);  // 勾选框边框色（未选）

    // ---- 尺寸 ----
    int borderRadius() const;          void setBorderRadius(int v);   // 行背景圆角
    int rowHeight() const;             void setRowHeight(int v);      // 行高
    int iconSize() const;              void setIconSize(int v);       // 图标尺寸
    int indent() const;                void setIndent(int v);         // 缩进
    int checkBoxSize() const;          void setCheckBoxSize(int v);   // 勾选框尺寸
    int fontSize() const;              void setFontSize(int v);       // 字体像素大小

    // ---- 三态自定义图标（留空则使用内置绘制） ----
    QString checkedIcon() const;       void setCheckedIcon(const QString &p);
    QString uncheckedIcon() const;     void setUncheckedIcon(const QString &p);
    QString partialIcon() const;       void setPartialIcon(const QString &p);

    // ---- 一键读写 ----
    QVariantMap toVariantMap() const;  // 导出全部样式（QColor → #AARRGGBB）
    void        fromVariantMap(const QVariantMap &map);

    // ---- 应用到视图 ----
    void applyToView(QTreeView *view) const;

signals:
    void styleChanged();

private:
    QColor  m_backgroundColor   = QColor(255, 255, 255);
    QColor  m_selectedColor     = QColor(51, 153, 255, 220);
    QColor  m_hoverColor        = QColor(230, 240, 255);
    QColor  m_textColor         = QColor(40, 40, 40);
    QColor  m_selectedTextColor = QColor(255, 255, 255);
    QColor  m_checkColor        = QColor(51, 153, 255);
    QColor  m_checkBorderColor  = QColor(180, 180, 180);
    int     m_borderRadius      = 4;
    int     m_rowHeight         = 28;
    int     m_iconSize          = 20;
    int     m_indent            = 18;
    int     m_checkBoxSize      = 16;
    int     m_fontSize          = 13;
    QString m_checkedIcon;
    QString m_uncheckedIcon;
    QString m_partialIcon;
};

// =====================================================================
//  TreeModel —— 构建 / 勾选联动 / JSON / XML
// =====================================================================
class TreeModel : public QStandardItemModel
{
    Q_OBJECT
public:
    enum ItemRoles {
        IdRole         = Qt::UserRole + 1,
        TypeRole       = Qt::UserRole + 2,
        CustomDataRole = Qt::UserRole + 3
    };
    explicit TreeModel(QObject *parent = nullptr);

    // ---- 数据装配 ----
    void setNodes(const QList<TreeNodeData *> &nodes);  // 用数据列表重建整棵树
    QList<TreeNodeData *> buildNodes() const;           // 导出为数据列表（调用方负责 delete）

    // ---- 批量导出 ----
    QVariantList allNodesData() const;                  // 按树顺序摊平导出全部节点属性
    QList<TreeNodeData *> checkedNodes() const;         // 所有勾选节点（含父节点）
    QList<TreeNodeData *> checkedLeafNodes() const;     // 仅勾选的叶子节点

    // ---- 序列化（文本） ----
    bool       loadJson(const QByteArray &data);        // 解析 JSON 失败返回 false
    QByteArray saveJson() const;                        // 输出缩进格式 JSON
    bool       loadXml(const QByteArray &data);
    QByteArray saveXml() const;

    // ---- 全选 / 全不选（递归所有层级） ----
    void setAllCheckState(Qt::CheckState state);

signals:
    void checkStateChanged();

private slots:
    void onItemChanged(QStandardItem *item);

private:
    QStandardItem *nodeToItem(TreeNodeData *node) const;
    TreeNodeData  *itemToNode(QStandardItem *item) const;
    QJsonObject    itemToJson(QStandardItem *item) const;
    QStandardItem *itemFromJson(const QJsonObject &obj);
    QDomElement    itemToXml(QDomDocument &doc, QStandardItem *item) const;
    QStandardItem *itemFromXml(const QDomElement &elem);
    void collectCheckedItems(QStandardItem *item, QList<QStandardItem *> &out, bool onlyLeaf) const;
    void collectNodesData(QStandardItem *item, QVariantList &out) const;
    void setChildrenCheckState(QStandardItem *item, Qt::CheckState state);
    void updateParentCheckState(QStandardItem *item);
    void recursiveSetState(QStandardItem *item, Qt::CheckState state);

    bool m_updating = false;
};

// =====================================================================
//  TreeDelegate —— 自绘委托
// =====================================================================
class TreeDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit TreeDelegate(TreeStyle *style, QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option,
               const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option,
                   const QModelIndex &index) const override;
    QWidget *createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                          const QModelIndex &index) const override;
    void setEditorData(QWidget *editor, const QModelIndex &index) const override;
    void setModelData(QWidget *editor, QAbstractItemModel *model,
                      const QModelIndex &index) const override;
    void updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                              const QModelIndex &index) const override;

    bool editorEvent(QEvent *event, QAbstractItemModel *model,
                     const QStyleOptionViewItem &option,
                     const QModelIndex &index) override;

private:
    QPixmap loadPixmap(const QString &path) const;
    void    drawCheckBox(QPainter *p, const QRect &rect, Qt::CheckState state) const;
    bool    isCheckBoxHit(const QStyleOptionViewItem &option, const QPoint &pos) const;
    void    toggleCheck(QAbstractItemModel *model, const QModelIndex &index) const;

    TreeStyle *m_style = nullptr;
};

// =====================================================================
//  TreeWidget —— 组合视图（Q_PROPERTY 一键接口）
// =====================================================================
class TreeWidget : public QTreeView
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap  styleMap     READ styleMap     WRITE setStyleMap     NOTIFY styleChanged)
    Q_PROPERTY(QString      jsonData     READ jsonData     WRITE setJsonData     NOTIFY jsonDataChanged)
    Q_PROPERTY(QString      xmlData      READ xmlData      WRITE setXmlData      NOTIFY jsonDataChanged)
    Q_PROPERTY(QVariantList allNodesData READ allNodesData                       NOTIFY jsonDataChanged)
public:
    explicit TreeWidget(QWidget *parent = nullptr);

    // ---- 子对象 ----
    TreeStyle *style() const;                          // 样式对象（可直接 set/get 单项）
    TreeModel *model() const;                          // 模型对象

    // ---- 样式一键读写 ----
    QVariantMap styleMap() const;                      // 导出全部样式
    void        setStyleMap(const QVariantMap &map);   // 批量应用样式

    // ---- 数据文本读写 ----
    QString jsonData() const;                          // 当前树 → JSON 字符串
    void    setJsonData(const QString &json);          // JSON 字符串 → 当前树
    QString xmlData() const;                           // 当前树 → XML 字符串
    void    setXmlData(const QString &xml);            // XML 字符串 → 当前树

    // ---- 批量获取 ----
    QVariantList allNodesData() const;                 // 按树顺序摊平导出全部节点属性

    // ---- 数据装配 ----
    void setNodes(const QList<TreeNodeData *> &nodes); // 用数据列表重建整棵树
    QList<TreeNodeData *> buildNodes() const;          // 导出为数据列表（调用方负责 delete）

    // ---- 勾选项 ----
    QList<TreeNodeData *> checkedNodes() const;        // 所有勾选节点（含父节点，调用方 delete）
    QList<TreeNodeData *> checkedLeafNodes() const;    // 仅勾选的叶子节点（调用方 delete）
    void checkAll();                                   // 递归全选
    void uncheckAll();                                 // 递归全不选

    // ---- 文件读写 ----
    bool saveJsonFile(const QString &path) const;      // 保存 JSON 文件，成功返回 true
    bool loadJsonFile(const QString &path);            // 从 JSON 文件加载，成功返回 true
    bool saveXmlFile(const QString &path) const;       // 保存 XML 文件，成功返回 true
    bool loadXmlFile(const QString &path);             // 从 XML 文件加载，成功返回 true
    QString lastError() const;                         // 最近一次文件操作的错误原因

    // ===================== 新增：编辑控制 =====================
    /** 全局设置所有节点是否可编辑。传入 false 后双击不会弹出编辑器。 */
    void setEditableAll(bool editable);
    /** 设置指定节点是否可编辑。只影响该节点。 */
    void setEditable(const QModelIndex &index, bool editable);
    /** 查询指定节点是否可编辑。 */
    bool isEditable(const QModelIndex &index) const;
    // ==========================================================

    // ===================== 新增：整行展开/缩回 =====================
    /** 设置是否“点击整行切换展开/缩回”。默认 false（只有箭头可展开）。 */
    void setClickRowToExpand(bool enable);
    /** 是否已开启“点击整行切换展开/缩回”。 */
    bool clickRowToExpand() const;
    // =============================================================

signals:
    void styleChanged();
    void jsonDataChanged();

protected:
    void mousePressEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;

private:
    TreeStyle    *m_style    = nullptr;
    TreeModel    *m_model    = nullptr;
    TreeDelegate *m_delegate = nullptr;
    QModelIndex   m_lastHover;
    mutable QString m_lastError;
    bool          m_clickRowToExpand = false;
};

#endif // TREEWIDGET_H
