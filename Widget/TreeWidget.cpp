#include "TreeWidget.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QMetaProperty>
#include <QPainter>
#include <QPainterPath>
#include <QLineEdit>
#include <QFontMetrics>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QHeaderView>
#include <QFile>
#include <QSaveFile>
#include <QFileInfo>
#include <QDir>
#include <QApplication>
#include <QStyle>

/* ===================================================================== */
/*  TreeNodeData                                                          */
/* ===================================================================== */
TreeNodeData::TreeNodeData(QObject *parent) : QObject(parent) {}
TreeNodeData::TreeNodeData(const QString &text, QObject *parent)
    : QObject(parent), m_text(text) {}
TreeNodeData::~TreeNodeData() { m_children.clear(); }

QString TreeNodeData::text() const { return m_text; }
void TreeNodeData::setText(const QString &v) { if (m_text==v) return; m_text=v; emit dataChanged(); }
QString TreeNodeData::iconPath() const { return m_iconPath; }
void TreeNodeData::setIconPath(const QString &v) { if (m_iconPath==v) return; m_iconPath=v; emit dataChanged(); }
int TreeNodeData::checkState() const { return m_checkState; }
void TreeNodeData::setCheckState(int v) { if (m_checkState==v) return; m_checkState=v; emit dataChanged(); }
bool TreeNodeData::isCheckable() const { return m_checkable; }
void TreeNodeData::setCheckable(bool v) { if (m_checkable==v) return; m_checkable=v; emit dataChanged(); }
bool TreeNodeData::isEditable() const { return m_editable; }
void TreeNodeData::setEditable(bool v) { if (m_editable==v) return; m_editable=v; emit dataChanged(); }
int TreeNodeData::id() const { return m_id; }
void TreeNodeData::setId(int v) { if (m_id==v) return; m_id=v; emit dataChanged(); }
QString TreeNodeData::type() const { return m_type; }
void TreeNodeData::setType(const QString &v) { if (m_type==v) return; m_type=v; emit dataChanged(); }
QVariantMap TreeNodeData::customData() const { return m_customData; }
void TreeNodeData::setCustomData(const QVariantMap &v) { if (m_customData==v) return; m_customData=v; emit dataChanged(); }

QList<TreeNodeData *> TreeNodeData::children() const { return m_children; }

void TreeNodeData::appendChild(TreeNodeData *child)
{
    if (!child || m_children.contains(child)) return;
    child->setParent(this);
    m_children.append(child);
}

void TreeNodeData::removeChild(TreeNodeData *child)
{
    if (!child) return;
    m_children.removeAll(child);
    child->setParent(nullptr);
}

TreeNodeData *TreeNodeData::childAt(int row) const
{
    return (row>=0 && row<m_children.size()) ? m_children.at(row) : nullptr;
}
TreeNodeData *TreeNodeData::parentNode() const
{
    return qobject_cast<TreeNodeData *>(parent());
}
int TreeNodeData::row() const
{
    TreeNodeData *p = parentNode();
    return p ? p->m_children.indexOf(const_cast<TreeNodeData *>(this)) : -1;
}

QVariantMap TreeNodeData::toPropertyMap() const
{
    QVariantMap map;
    const QMetaObject *mo = metaObject();
    for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i) {
        const QMetaProperty prop = mo->property(i);
        if (prop.isReadable())
            map.insert(QString::fromLatin1(prop.name()), prop.read(this));
    }
    return map;
}

void TreeNodeData::setPropertyMap(const QVariantMap &map)
{
    const bool old = blockSignals(true);
    const QMetaObject *mo = metaObject();
    for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i) {
        QMetaProperty prop = mo->property(i);
        if (!prop.isWritable()) continue;
        const QString key = QString::fromLatin1(prop.name());
        if (!map.contains(key)) continue;
        prop.write(this, map.value(key));
    }
    blockSignals(old);
    emit dataChanged();
}

QVariantMap TreeNodeData::toVariantMap() const
{
    QVariantMap map = toPropertyMap();
    QVariantList childList;
    for (TreeNodeData *c : m_children)
        childList.append(c->toVariantMap());
    map.insert(QStringLiteral("children"), childList);
    return map;
}

void TreeNodeData::setVariantMap(const QVariantMap &map)
{
    qDeleteAll(m_children);
    m_children.clear();
    setPropertyMap(map);
    for (const QVariant &v : map.value(QStringLiteral("children")).toList()) {
        if (!v.canConvert<QVariantMap>()) continue;
        auto *child = new TreeNodeData();
        child->setVariantMap(v.toMap());
        appendChild(child);
    }
}

QJsonObject TreeNodeData::toJson() const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("text"),       m_text);
    obj.insert(QStringLiteral("iconPath"),   m_iconPath);
    obj.insert(QStringLiteral("checkState"), m_checkState);
    obj.insert(QStringLiteral("checkable"),  m_checkable);
    obj.insert(QStringLiteral("editable"),   m_editable);
    obj.insert(QStringLiteral("id"),         m_id);
    obj.insert(QStringLiteral("type"),       m_type);
    obj.insert(QStringLiteral("customData"), QJsonObject::fromVariantMap(m_customData));
    if (!m_children.isEmpty()) {
        QJsonArray arr;
        for (TreeNodeData *c : m_children)
            arr.append(c->toJson());
        obj.insert(QStringLiteral("children"), arr);
    }
    return obj;
}

void TreeNodeData::setJson(const QJsonObject &obj)
{
    qDeleteAll(m_children);
    m_children.clear();
    m_text       = obj.value(QStringLiteral("text")).toString();
    m_iconPath   = obj.value(QStringLiteral("iconPath")).toString();
    m_checkState = obj.value(QStringLiteral("checkState")).toInt(0);
    m_checkable  = obj.value(QStringLiteral("checkable")).toBool(true);
    m_editable   = obj.value(QStringLiteral("editable")).toBool(true);
    m_id         = obj.value(QStringLiteral("id")).toInt(-1);
    m_type       = obj.value(QStringLiteral("type")).toString();
    m_customData = obj.value(QStringLiteral("customData")).toObject().toVariantMap();
    for (const QJsonValue &v : obj.value(QStringLiteral("children")).toArray()) {
        if (!v.isObject()) continue;
        auto *child = new TreeNodeData();
        child->setJson(v.toObject());
        appendChild(child);
    }
    emit dataChanged();
}

void TreeNodeData::writeXml(QDomDocument &doc, QDomElement &parentElem) const
{
    QDomElement e = doc.createElement(QStringLiteral("node"));
    e.setAttribute(QStringLiteral("text"),       m_text);
    e.setAttribute(QStringLiteral("iconPath"),   m_iconPath);
    e.setAttribute(QStringLiteral("checkState"), m_checkState);
    e.setAttribute(QStringLiteral("checkable"),  m_checkable ? 1 : 0);
    e.setAttribute(QStringLiteral("editable"),   m_editable ? 1 : 0);
    e.setAttribute(QStringLiteral("id"),         m_id);
    e.setAttribute(QStringLiteral("type"),       m_type);
    e.setAttribute(QStringLiteral("customData"),
                   QString::fromUtf8(QJsonDocument::fromVariant(m_customData)
                                         .toJson(QJsonDocument::Compact)));
    for (TreeNodeData *c : m_children)
        c->writeXml(doc, e);
    parentElem.appendChild(e);
}

void TreeNodeData::readXml(const QDomElement &elem)
{
    qDeleteAll(m_children);
    m_children.clear();
    m_text       = elem.attribute(QStringLiteral("text"));
    m_iconPath   = elem.attribute(QStringLiteral("iconPath"));
    m_checkState = elem.attribute(QStringLiteral("checkState")).toInt();
    m_checkable  = elem.attribute(QStringLiteral("checkable"), QStringLiteral("1")).toInt() != 0;
    m_editable   = elem.attribute(QStringLiteral("editable"),  QStringLiteral("1")).toInt() != 0;
    m_id         = elem.attribute(QStringLiteral("id"), QStringLiteral("-1")).toInt();
    m_type       = elem.attribute(QStringLiteral("type"));
    const QByteArray cd = elem.attribute(QStringLiteral("customData")).toUtf8();
    if (!cd.isEmpty()) {
        const QJsonDocument jd = QJsonDocument::fromJson(cd);
        if (jd.isObject()) m_customData = jd.object().toVariantMap();
    }
    for (QDomElement child = elem.firstChildElement(QStringLiteral("node"));
         !child.isNull();
         child = child.nextSiblingElement(QStringLiteral("node"))) {
        auto *n = new TreeNodeData();
        n->readXml(child);
        appendChild(n);
    }
    emit dataChanged();
}

/* ===================================================================== */
/*  TreeStyle                                                             */
/* ===================================================================== */
TreeStyle::TreeStyle(QObject *parent) : QObject(parent) {}

QColor TreeStyle::backgroundColor() const { return m_backgroundColor; }
void TreeStyle::setBackgroundColor(const QColor &c) { if (m_backgroundColor==c) return; m_backgroundColor=c; emit styleChanged(); }
QColor TreeStyle::selectedColor() const { return m_selectedColor; }
void TreeStyle::setSelectedColor(const QColor &c) { if (m_selectedColor==c) return; m_selectedColor=c; emit styleChanged(); }
QColor TreeStyle::hoverColor() const { return m_hoverColor; }
void TreeStyle::setHoverColor(const QColor &c) { if (m_hoverColor==c) return; m_hoverColor=c; emit styleChanged(); }
QColor TreeStyle::textColor() const { return m_textColor; }
void TreeStyle::setTextColor(const QColor &c) { if (m_textColor==c) return; m_textColor=c; emit styleChanged(); }
QColor TreeStyle::selectedTextColor() const { return m_selectedTextColor; }
void TreeStyle::setSelectedTextColor(const QColor &c) { if (m_selectedTextColor==c) return; m_selectedTextColor=c; emit styleChanged(); }
QColor TreeStyle::checkColor() const { return m_checkColor; }
void TreeStyle::setCheckColor(const QColor &c) { if (m_checkColor==c) return; m_checkColor=c; emit styleChanged(); }
QColor TreeStyle::checkBorderColor() const { return m_checkBorderColor; }
void TreeStyle::setCheckBorderColor(const QColor &c) { if (m_checkBorderColor==c) return; m_checkBorderColor=c; emit styleChanged(); }
int TreeStyle::borderRadius() const { return m_borderRadius; }
void TreeStyle::setBorderRadius(int v) { if (m_borderRadius==v) return; m_borderRadius=v; emit styleChanged(); }
int TreeStyle::rowHeight() const { return m_rowHeight; }
void TreeStyle::setRowHeight(int v) { if (m_rowHeight==v) return; m_rowHeight=v; emit styleChanged(); }
int TreeStyle::iconSize() const { return m_iconSize; }
void TreeStyle::setIconSize(int v) { if (m_iconSize==v) return; m_iconSize=v; emit styleChanged(); }
int TreeStyle::indent() const { return m_indent; }
void TreeStyle::setIndent(int v) { if (m_indent==v) return; m_indent=v; emit styleChanged(); }
int TreeStyle::checkBoxSize() const { return m_checkBoxSize; }
void TreeStyle::setCheckBoxSize(int v) { if (m_checkBoxSize==v) return; m_checkBoxSize=v; emit styleChanged(); }
int TreeStyle::fontSize() const { return m_fontSize; }
void TreeStyle::setFontSize(int v) { if (m_fontSize==v) return; m_fontSize=v; emit styleChanged(); }
QString TreeStyle::checkedIcon() const { return m_checkedIcon; }
void TreeStyle::setCheckedIcon(const QString &p) { if (m_checkedIcon==p) return; m_checkedIcon=p; emit styleChanged(); }
QString TreeStyle::uncheckedIcon() const { return m_uncheckedIcon; }
void TreeStyle::setUncheckedIcon(const QString &p) { if (m_uncheckedIcon==p) return; m_uncheckedIcon=p; emit styleChanged(); }
QString TreeStyle::partialIcon() const { return m_partialIcon; }
void TreeStyle::setPartialIcon(const QString &p) { if (m_partialIcon==p) return; m_partialIcon=p; emit styleChanged(); }

QVariantMap TreeStyle::toVariantMap() const
{
    QVariantMap map;
    const QMetaObject *mo = metaObject();
    for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i) {
        const QMetaProperty prop = mo->property(i);
        if (!prop.isReadable()) continue;
        QVariant v = prop.read(this);
        if (v.userType() == QMetaType::QColor)
            v = v.value<QColor>().name(QColor::HexArgb);
        map.insert(QString::fromLatin1(prop.name()), v);
    }
    return map;
}

void TreeStyle::fromVariantMap(const QVariantMap &map)
{
    const bool old = blockSignals(true);
    const QMetaObject *mo = metaObject();
    for (int i = mo->propertyOffset(); i < mo->propertyCount(); ++i) {
        QMetaProperty prop = mo->property(i);
        if (!prop.isWritable()) continue;
        const QString key = QString::fromLatin1(prop.name());
        if (!map.contains(key)) continue;
        prop.write(this, map.value(key));
    }
    blockSignals(old);
    emit styleChanged();
}

void TreeStyle::applyToView(QTreeView *view) const
{
    if (!view) return;
    view->setIndentation(m_indent);
    view->setIconSize(QSize(m_iconSize, m_iconSize));
    view->setStyleSheet(QStringLiteral("QTreeView { border: none; background: transparent; }"));
    view->header()->setSectionResizeMode(QHeaderView::Stretch);
}

/* ===================================================================== */
/*  TreeModel                                                             */
/* ===================================================================== */
TreeModel::TreeModel(QObject *parent) : QStandardItemModel(parent)
{
    connect(this, &QStandardItemModel::itemChanged, this, &TreeModel::onItemChanged);
}

QStandardItem *TreeModel::nodeToItem(TreeNodeData *node) const
{
    auto *item = new QStandardItem;
    item->setText(node->text());
    item->setEditable(node->isEditable());
    item->setData(node->iconPath(), Qt::DecorationRole);
    item->setData(node->id(), IdRole);
    item->setData(node->type(), TypeRole);
    item->setData(node->customData(), CustomDataRole);
    if (node->isCheckable()) {
        item->setCheckable(true);
        item->setUserTristate(true);
        item->setCheckState(static_cast<Qt::CheckState>(node->checkState()));
    }
    for (TreeNodeData *c : node->children())
        item->appendRow(nodeToItem(c));
    return item;
}

TreeNodeData *TreeModel::itemToNode(QStandardItem *item) const
{
    auto *node = new TreeNodeData();
    node->setText(item->text());
    node->setIconPath(item->data(Qt::DecorationRole).toString());
    node->setCheckable(item->isCheckable());
    node->setCheckState(item->isCheckable() ? static_cast<int>(item->checkState())
                                            : static_cast<int>(Qt::Unchecked));
    node->setEditable(item->isEditable());
    node->setId(item->data(IdRole).toInt());
    node->setType(item->data(TypeRole).toString());
    node->setCustomData(item->data(CustomDataRole).toMap());
    for (int i = 0; i < item->rowCount(); ++i)
        if (QStandardItem *c = item->child(i))
            node->appendChild(itemToNode(c));
    return node;
}

void TreeModel::setNodes(const QList<TreeNodeData *> &nodes)
{
    m_updating = true;
    clear();
    for (TreeNodeData *n : nodes)
        if (n) appendRow(nodeToItem(n));
    m_updating = false;
}

QList<TreeNodeData *> TreeModel::buildNodes() const
{
    QList<TreeNodeData *> result;
    for (int i = 0; i < rowCount(); ++i)
        if (QStandardItem *it = item(i))
            result.append(itemToNode(it));
    return result;
}

QVariantList TreeModel::allNodesData() const
{
    QVariantList list;
    for (int i = 0; i < rowCount(); ++i)
        if (QStandardItem *it = item(i))
            collectNodesData(it, list);
    return list;
}

void TreeModel::collectNodesData(QStandardItem *item, QVariantList &out) const
{
    QVariantMap m;
    m.insert(QStringLiteral("text"),       item->text());
    m.insert(QStringLiteral("iconPath"),   item->data(Qt::DecorationRole).toString());
    m.insert(QStringLiteral("checkState"), item->isCheckable() ? static_cast<int>(item->checkState())
                                                               : static_cast<int>(Qt::Unchecked));
    m.insert(QStringLiteral("checkable"),  item->isCheckable());
    m.insert(QStringLiteral("editable"),   item->isEditable());
    m.insert(QStringLiteral("id"),         item->data(IdRole).toInt());
    m.insert(QStringLiteral("type"),       item->data(TypeRole).toString());
    m.insert(QStringLiteral("customData"), item->data(CustomDataRole).toMap());
    out.append(m);
    for (int i = 0; i < item->rowCount(); ++i)
        if (QStandardItem *c = item->child(i))
            collectNodesData(c, out);
}

void TreeModel::onItemChanged(QStandardItem *item)
{
    if (m_updating || !item) return;
    const QVariant v = item->data(Qt::CheckStateRole);
    if (!v.isValid()) return;
    m_updating = true;
    const Qt::CheckState state = static_cast<Qt::CheckState>(v.toInt());
    if (state != Qt::PartiallyChecked)
        setChildrenCheckState(item, state);
    updateParentCheckState(item);
    m_updating = false;
    emit checkStateChanged();
}

void TreeModel::setChildrenCheckState(QStandardItem *item, Qt::CheckState state)
{
    for (int i = 0; i < item->rowCount(); ++i) {
        QStandardItem *child = item->child(i);
        if (!child) continue;
        if (child->isCheckable() && child->checkState() != state)
            child->setCheckState(state);
        setChildrenCheckState(child, state);
    }
}

void TreeModel::updateParentCheckState(QStandardItem *item)
{
    QStandardItem *p = item->parent();
    if (!p || !p->isCheckable()) return;
    int checked = 0, partial = 0, total = 0;
    for (int i = 0; i < p->rowCount(); ++i) {
        QStandardItem *c = p->child(i);
        if (!c || !c->isCheckable()) continue;
        ++total;
        const Qt::CheckState s = c->checkState();
        if (s == Qt::Checked) ++checked;
        else if (s == Qt::PartiallyChecked) ++partial;
    }
    if (total == 0) return;
    Qt::CheckState ns;
    if (checked == total) ns = Qt::Checked;
    else if (checked == 0 && partial == 0) ns = Qt::Unchecked;
    else ns = Qt::PartiallyChecked;
    if (p->checkState() != ns)
        p->setCheckState(ns);
    updateParentCheckState(p);
}

void TreeModel::collectCheckedItems(QStandardItem *item, QList<QStandardItem *> &out, bool onlyLeaf) const
{
    for (int i = 0; i < item->rowCount(); ++i) {
        QStandardItem *c = item->child(i);
        if (!c) continue;
        const bool isChecked = c->isCheckable() && c->checkState() == Qt::Checked;
        const bool isLeaf    = (c->rowCount() == 0);
        if (isChecked && (!onlyLeaf || isLeaf))
            out.append(c);
        collectCheckedItems(c, out, onlyLeaf);
    }
}

QList<TreeNodeData *> TreeModel::checkedNodes() const
{
    QList<QStandardItem *> items;
    for (int i = 0; i < rowCount(); ++i)
        collectCheckedItems(item(i), items, false);
    QList<TreeNodeData *> result;
    for (QStandardItem *it : items) result.append(itemToNode(it));
    return result;
}

QList<TreeNodeData *> TreeModel::checkedLeafNodes() const
{
    QList<QStandardItem *> items;
    for (int i = 0; i < rowCount(); ++i)
        collectCheckedItems(item(i), items, true);
    QList<TreeNodeData *> result;
    for (QStandardItem *it : items) result.append(itemToNode(it));
    return result;
}

void TreeModel::recursiveSetState(QStandardItem *item, Qt::CheckState state)
{
    if (item->isCheckable())
        item->setCheckState(state);
    for (int i = 0; i < item->rowCount(); ++i)
        if (QStandardItem *c = item->child(i))
            recursiveSetState(c, state);
}

void TreeModel::setAllCheckState(Qt::CheckState state)
{
    m_updating = true;
    for (int i = 0; i < rowCount(); ++i)
        if (QStandardItem *it = item(i))
            recursiveSetState(it, state);
    m_updating = false;
    emit checkStateChanged();
}

QJsonObject TreeModel::itemToJson(QStandardItem *item) const
{
    QJsonObject obj;
    obj.insert(QStringLiteral("text"),       item->text());
    obj.insert(QStringLiteral("iconPath"),   item->data(Qt::DecorationRole).toString());
    obj.insert(QStringLiteral("checkState"), item->isCheckable() ? static_cast<int>(item->checkState())
                                                                 : static_cast<int>(Qt::Unchecked));
    obj.insert(QStringLiteral("checkable"),  item->isCheckable());
    obj.insert(QStringLiteral("editable"),   item->isEditable());
    obj.insert(QStringLiteral("id"),         item->data(IdRole).toInt());
    obj.insert(QStringLiteral("type"),       item->data(TypeRole).toString());
    obj.insert(QStringLiteral("customData"), QJsonObject::fromVariantMap(item->data(CustomDataRole).toMap()));
    if (item->rowCount() > 0) {
        QJsonArray arr;
        for (int i = 0; i < item->rowCount(); ++i)
            if (QStandardItem *c = item->child(i))
                arr.append(itemToJson(c));
        obj.insert(QStringLiteral("children"), arr);
    }
    return obj;
}

QStandardItem *TreeModel::itemFromJson(const QJsonObject &obj)
{
    auto *item = new QStandardItem;
    item->setText(obj.value(QStringLiteral("text")).toString());
    item->setData(obj.value(QStringLiteral("iconPath")).toString(), Qt::DecorationRole);
    const bool checkable = obj.value(QStringLiteral("checkable")).toBool(true);
    item->setCheckable(checkable);
    item->setUserTristate(true);
    if (checkable)
        item->setCheckState(static_cast<Qt::CheckState>(obj.value(QStringLiteral("checkState")).toInt(0)));
    item->setEditable(obj.value(QStringLiteral("editable")).toBool(true));
    item->setData(obj.value(QStringLiteral("id")).toInt(-1), IdRole);
    item->setData(obj.value(QStringLiteral("type")).toString(), TypeRole);
    item->setData(obj.value(QStringLiteral("customData")).toObject().toVariantMap(), CustomDataRole);
    for (const QJsonValue &v : obj.value(QStringLiteral("children")).toArray())
        if (v.isObject())
            item->appendRow(itemFromJson(v.toObject()));
    return item;
}

QByteArray TreeModel::saveJson() const
{
    QJsonArray arr;
    for (int i = 0; i < rowCount(); ++i)
        if (QStandardItem *it = item(i))
            arr.append(itemToJson(it));
    return QJsonDocument(arr).toJson(QJsonDocument::Indented);
}

bool TreeModel::loadJson(const QByteArray &data)
{
    QJsonParseError err;
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError) return false;
    m_updating = true;
    clear();
    if (doc.isArray()) {
        for (const QJsonValue &v : doc.array())
            if (v.isObject()) appendRow(itemFromJson(v.toObject()));
    } else if (doc.isObject()) {
        appendRow(itemFromJson(doc.object()));
    }
    m_updating = false;
    return true;
}

QDomElement TreeModel::itemToXml(QDomDocument &doc, QStandardItem *item) const
{
    QDomElement e = doc.createElement(QStringLiteral("node"));
    e.setAttribute(QStringLiteral("text"),       item->text());
    e.setAttribute(QStringLiteral("iconPath"),   item->data(Qt::DecorationRole).toString());
    e.setAttribute(QStringLiteral("checkState"), item->isCheckable() ? static_cast<int>(item->checkState())
                                                                     : static_cast<int>(Qt::Unchecked));
    e.setAttribute(QStringLiteral("checkable"),  item->isCheckable() ? 1 : 0);
    e.setAttribute(QStringLiteral("editable"),   item->isEditable() ? 1 : 0);
    e.setAttribute(QStringLiteral("id"),         item->data(IdRole).toInt());
    e.setAttribute(QStringLiteral("type"),       item->data(TypeRole).toString());
    e.setAttribute(QStringLiteral("customData"),
                   QString::fromUtf8(QJsonDocument::fromVariant(item->data(CustomDataRole).toMap())
                                         .toJson(QJsonDocument::Compact)));
    for (int i = 0; i < item->rowCount(); ++i)
        if (QStandardItem *c = item->child(i))
            e.appendChild(itemToXml(doc, c));
    return e;
}

QStandardItem *TreeModel::itemFromXml(const QDomElement &elem)
{
    auto *item = new QStandardItem;
    item->setText(elem.attribute(QStringLiteral("text")));
    item->setData(elem.attribute(QStringLiteral("iconPath")), Qt::DecorationRole);
    const bool checkable = elem.attribute(QStringLiteral("checkable"), QStringLiteral("1")).toInt() != 0;
    item->setCheckable(checkable);
    item->setUserTristate(true);
    if (checkable)
        item->setCheckState(static_cast<Qt::CheckState>(
            elem.attribute(QStringLiteral("checkState"), QStringLiteral("0")).toInt()));
    item->setEditable(elem.attribute(QStringLiteral("editable"), QStringLiteral("1")).toInt() != 0);
    item->setData(elem.attribute(QStringLiteral("id"), QStringLiteral("-1")).toInt(), IdRole);
    item->setData(elem.attribute(QStringLiteral("type")), TypeRole);
    const QByteArray cd = elem.attribute(QStringLiteral("customData")).toUtf8();
    if (!cd.isEmpty()) {
        const QJsonDocument jd = QJsonDocument::fromJson(cd);
        if (jd.isObject())
            item->setData(jd.object().toVariantMap(), CustomDataRole);
    }
    for (QDomElement child = elem.firstChildElement(QStringLiteral("node"));
         !child.isNull();
         child = child.nextSiblingElement(QStringLiteral("node")))
        item->appendRow(itemFromXml(child));
    return item;
}

QByteArray TreeModel::saveXml() const
{
    QDomDocument doc;
    QDomElement root = doc.createElement(QStringLiteral("tree"));
    doc.appendChild(root);
    for (int i = 0; i < rowCount(); ++i)
        if (QStandardItem *it = item(i))
            root.appendChild(itemToXml(doc, it));
    return doc.toByteArray(2);
}

bool TreeModel::loadXml(const QByteArray &data)
{
    QDomDocument doc;
    QString errMsg;
    int errLine = 0, errCol = 0;
    if (!doc.setContent(data, &errMsg, &errLine, &errCol)) return false;
    QDomElement root = doc.documentElement();
    if (root.tagName() != QStringLiteral("tree")) return false;
    m_updating = true;
    clear();
    for (QDomElement e = root.firstChildElement(QStringLiteral("node"));
         !e.isNull();
         e = e.nextSiblingElement(QStringLiteral("node")))
        appendRow(itemFromXml(e));
    m_updating = false;
    return true;
}

/* ===================================================================== */
/*  TreeDelegate                                                          */
/* ===================================================================== */
TreeDelegate::TreeDelegate(TreeStyle *style, QObject *parent)
    : QStyledItemDelegate(parent), m_style(style) {}

QPixmap TreeDelegate::loadPixmap(const QString &path) const
{
    if (path.isEmpty()) return QPixmap();
    return QPixmap(path);
}

QSize TreeDelegate::sizeHint(const QStyleOptionViewItem &option,
                             const QModelIndex &index) const
{
    Q_UNUSED(option); Q_UNUSED(index);
    const int h = qMax(m_style->rowHeight(),
                       qMax(m_style->iconSize(), m_style->checkBoxSize()) + 8);
    return QSize(240, h);
}

void TreeDelegate::drawCheckBox(QPainter *p, const QRect &rect, Qt::CheckState state) const
{
    p->save();
    p->setRenderHint(QPainter::Antialiasing, true);
    const QRect r = rect.adjusted(1, 1, -1, -1);

    if (state == Qt::Unchecked) {
        p->setPen(QPen(m_style->checkBorderColor(), 1.2));
        p->setBrush(QColor(255, 255, 255));
        p->drawRoundedRect(r, 3, 3);
    } else if (state == Qt::Checked) {
        p->setPen(Qt::NoPen);
        p->setBrush(m_style->checkColor());
        p->drawRoundedRect(r, 3, 3);
        QPen pen(Qt::white, 2);
        pen.setCapStyle(Qt::RoundCap);
        pen.setJoinStyle(Qt::RoundJoin);
        p->setPen(pen);
        const qreal x1 = r.left() + r.width() * 0.22;
        const qreal y1 = r.top()  + r.height() * 0.52;
        const qreal x2 = r.left() + r.width() * 0.42;
        const qreal y2 = r.top()  + r.height() * 0.72;
        const qreal x3 = r.left() + r.width() * 0.78;
        const qreal y3 = r.top()  + r.height() * 0.30;
        p->drawLine(QPointF(x1, y1), QPointF(x2, y2));
        p->drawLine(QPointF(x2, y2), QPointF(x3, y3));
    } else {
        p->setPen(Qt::NoPen);
        p->setBrush(m_style->checkColor());
        p->drawRoundedRect(r, 3, 3);
        QPen pen(Qt::white, 2);
        pen.setCapStyle(Qt::RoundCap);
        p->setPen(pen);
        p->drawLine(QPointF(r.left() + r.width() * 0.25, r.center().y()),
                    QPointF(r.left() + r.width() * 0.75, r.center().y()));
    }
    p->restore();
}

void TreeDelegate::paint(QPainter *painter, const QStyleOptionViewItem &option,
                         const QModelIndex &index) const
{
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing, true);
    painter->setClipRect(option.rect);

    const QRect rect = option.rect.adjusted(1, 1, -1, -1);
    const int  cy   = rect.center().y();

    QColor bg = m_style->backgroundColor();
    if (option.state & QStyle::State_Selected) bg = m_style->selectedColor();
    else if (option.state & QStyle::State_MouseOver) bg = m_style->hoverColor();
    if (bg.alpha() > 0) {
        painter->setPen(Qt::NoPen);
        painter->setBrush(bg);
        if (m_style->borderRadius() > 0)
            painter->drawRoundedRect(rect, m_style->borderRadius(), m_style->borderRadius());
        else
            painter->drawRect(rect);
    }

    int x = rect.left() + 4;

    const QVariant checkVar = index.data(Qt::CheckStateRole);
    if (checkVar.isValid()) {
        const int cbSize = m_style->checkBoxSize();
        const QRect cbRect(x, cy - cbSize / 2, cbSize, cbSize);
        const Qt::CheckState st = static_cast<Qt::CheckState>(checkVar.toInt());
        const QString iconPath = (st == Qt::Checked)          ? m_style->checkedIcon()
                               : (st == Qt::PartiallyChecked) ? m_style->partialIcon()
                                                              : m_style->uncheckedIcon();
        const QPixmap pm = loadPixmap(iconPath);
        if (!pm.isNull())
            painter->drawPixmap(cbRect, pm.scaled(cbRect.size(), Qt::KeepAspectRatio,
                                                  Qt::SmoothTransformation));
        else
            drawCheckBox(painter, cbRect, st);
        x += cbSize + 6;
    }

    const int iconSize = m_style->iconSize();
    const QPixmap iconPm = loadPixmap(index.data(Qt::DecorationRole).toString());
    if (!iconPm.isNull()) {
        const QRect iconRect(x, cy - iconSize / 2, iconSize, iconSize);
        painter->drawPixmap(iconRect, iconPm.scaled(iconRect.size(), Qt::KeepAspectRatio,
                                                    Qt::SmoothTransformation));
        x += iconSize + 6;
    }

    QFont f = option.font;
    f.setPixelSize(m_style->fontSize());
    painter->setFont(f);
    const QString text = index.data(Qt::DisplayRole).toString();
    const QRect textRect(x, rect.top(), rect.right() - x - 4, rect.height());
    const QFontMetrics fm(f);
    const QString elided = fm.elidedText(text, Qt::ElideRight, textRect.width());
    painter->setPen((option.state & QStyle::State_Selected) ? m_style->selectedTextColor()
                                                            : m_style->textColor());
    painter->drawText(textRect, Qt::AlignVCenter | Qt::AlignLeft, elided);

    painter->restore();
}

QWidget *TreeDelegate::createEditor(QWidget *parent, const QStyleOptionViewItem &option,
                                    const QModelIndex &index) const
{
    Q_UNUSED(option);
    // 关键：不可编辑的项不创建编辑器，双击无反应
    if (!(index.flags() & Qt::ItemIsEditable)) return nullptr;
    return new QLineEdit(parent);
}

void TreeDelegate::setEditorData(QWidget *editor, const QModelIndex &index) const
{
    if (auto *edit = qobject_cast<QLineEdit *>(editor))
        edit->setText(index.data(Qt::DisplayRole).toString());
}

void TreeDelegate::setModelData(QWidget *editor, QAbstractItemModel *model,
                                const QModelIndex &index) const
{
    if (auto *edit = qobject_cast<QLineEdit *>(editor))
        model->setData(index, edit->text(), Qt::EditRole);
}

void TreeDelegate::updateEditorGeometry(QWidget *editor, const QStyleOptionViewItem &option,
                                        const QModelIndex &index) const
{
    Q_UNUSED(index);
    editor->setGeometry(option.rect.adjusted(4, 1, -4, -1));
}

bool TreeDelegate::isCheckBoxHit(const QStyleOptionViewItem &option, const QPoint &pos) const
{
    const QRect rect = option.rect.adjusted(1, 1, -1, -1);
    const int cbSize = m_style->checkBoxSize();
    const QRect cbRect(rect.left() + 4, rect.center().y() - cbSize / 2, cbSize, cbSize);
    return cbRect.contains(pos);
}

void TreeDelegate::toggleCheck(QAbstractItemModel *model, const QModelIndex &index) const
{
    const QVariant v = index.data(Qt::CheckStateRole);
    if (!v.isValid()) return;
    const Qt::CheckState cur = static_cast<Qt::CheckState>(v.toInt());
    const Qt::CheckState next = (cur == Qt::Checked || cur == Qt::PartiallyChecked)
                                    ? Qt::Unchecked : Qt::Checked;
    model->setData(index, next, Qt::CheckStateRole);
}

bool TreeDelegate::editorEvent(QEvent *event, QAbstractItemModel *model,
                               const QStyleOptionViewItem &option,
                               const QModelIndex &index)
{
    if (event->type() == QEvent::MouseButtonRelease) {
        QMouseEvent *me = static_cast<QMouseEvent *>(event);
        if (me->button() == Qt::LeftButton && isCheckBoxHit(option, me->pos())) {
            toggleCheck(model, index);
            return true;
        }
    }
    if (event->type() == QEvent::KeyPress) {
        QKeyEvent *ke = static_cast<QKeyEvent *>(event);
        if (ke->key() == Qt::Key_Space && index.data(Qt::CheckStateRole).isValid()) {
            toggleCheck(model, index);
            return true;
        }
    }
    return QStyledItemDelegate::editorEvent(event, model, option, index);
}

/* ===================================================================== */
/*  TreeWidget                                                            */
/* ===================================================================== */
TreeWidget::TreeWidget(QWidget *parent) : QTreeView(parent)
{
    m_style    = new TreeStyle(this);
    m_model    = new TreeModel(this);
    m_delegate = new TreeDelegate(m_style, this);

    setModel(m_model);
    setItemDelegate(m_delegate);
    setHeaderHidden(true);
    setUniformRowHeights(false);
    setAlternatingRowColors(false);
    setMouseTracking(true);
    setSelectionBehavior(QAbstractItemView::SelectRows);
    setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    setExpandsOnDoubleClick(false);
    setAnimated(true);
    setRootIsDecorated(true);
    setAllColumnsShowFocus(true);
    setFrameShape(QFrame::NoFrame);

    m_style->applyToView(this);
    connect(m_style, &TreeStyle::styleChanged, this, [this] {
        m_style->applyToView(this);
        viewport()->update();
        emit styleChanged();
    });
}

TreeStyle *TreeWidget::style() const { return m_style; }
TreeModel *TreeWidget::model() const { return m_model; }

QVariantMap TreeWidget::styleMap() const { return m_style->toVariantMap(); }
void TreeWidget::setStyleMap(const QVariantMap &map) { m_style->fromVariantMap(map); }

QString TreeWidget::jsonData() const { return QString::fromUtf8(m_model->saveJson()); }
void TreeWidget::setJsonData(const QString &json)
{
    m_model->loadJson(json.toUtf8());
    emit jsonDataChanged();
}

QString TreeWidget::xmlData() const { return QString::fromUtf8(m_model->saveXml()); }
void TreeWidget::setXmlData(const QString &xml)
{
    m_model->loadXml(xml.toUtf8());
    emit jsonDataChanged();
}

QVariantList TreeWidget::allNodesData() const { return m_model->allNodesData(); }

void TreeWidget::setNodes(const QList<TreeNodeData *> &nodes)
{
    m_model->setNodes(nodes);
    expandAll();
    emit jsonDataChanged();
}

QList<TreeNodeData *> TreeWidget::buildNodes() const { return m_model->buildNodes(); }
QList<TreeNodeData *> TreeWidget::checkedNodes() const { return m_model->checkedNodes(); }
QList<TreeNodeData *> TreeWidget::checkedLeafNodes() const { return m_model->checkedLeafNodes(); }
void TreeWidget::checkAll()   { m_model->setAllCheckState(Qt::Checked); }
void TreeWidget::uncheckAll() { m_model->setAllCheckState(Qt::Unchecked); }

void TreeWidget::mouseMoveEvent(QMouseEvent *e)
{
    const QModelIndex idx = indexAt(e->pos());
    if (idx != m_lastHover) { m_lastHover = idx; viewport()->update(); }
    QTreeView::mouseMoveEvent(e);
}

/* ===================================================================== */
/*  文件读写接口                                                          */
/* ===================================================================== */
bool TreeWidget::saveJsonFile(const QString &path) const
{
    m_lastError.clear();
    if (path.isEmpty()) { m_lastError = QStringLiteral("路径为空"); return false; }
    QString p = path;
    if (QFileInfo(p).suffix().isEmpty()) p += QStringLiteral(".json");

    const QByteArray data = m_model->saveJson();
    QSaveFile f(p);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_lastError = f.errorString(); return false;
    }
    if (f.write(data) != data.size()) {
        m_lastError = f.errorString(); f.cancelWriting(); return false;
    }
    if (!f.commit()) { m_lastError = f.errorString(); return false; }
    return true;
}

bool TreeWidget::loadJsonFile(const QString &path)
{
    m_lastError.clear();
    if (path.isEmpty()) { m_lastError = QStringLiteral("路径为空"); return false; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) { m_lastError = f.errorString(); return false; }
    const QByteArray data = f.readAll();
    f.close();
    if (!m_model->loadJson(data)) { m_lastError = QStringLiteral("JSON 解析失败"); return false; }
    expandAll();
    emit jsonDataChanged();
    return true;
}

bool TreeWidget::saveXmlFile(const QString &path) const
{
    m_lastError.clear();
    if (path.isEmpty()) { m_lastError = QStringLiteral("路径为空"); return false; }
    QString p = path;
    if (QFileInfo(p).suffix().isEmpty()) p += QStringLiteral(".xml");

    const QByteArray data = m_model->saveXml();
    QSaveFile f(p);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        m_lastError = f.errorString(); return false;
    }
    if (f.write(data) != data.size()) {
        m_lastError = f.errorString(); f.cancelWriting(); return false;
    }
    if (!f.commit()) { m_lastError = f.errorString(); return false; }
    return true;
}

bool TreeWidget::loadXmlFile(const QString &path)
{
    m_lastError.clear();
    if (path.isEmpty()) { m_lastError = QStringLiteral("路径为空"); return false; }
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) { m_lastError = f.errorString(); return false; }
    const QByteArray data = f.readAll();
    f.close();
    if (!m_model->loadXml(data)) { m_lastError = QStringLiteral("XML 解析失败"); return false; }
    expandAll();
    emit jsonDataChanged();
    return true;
}

QString TreeWidget::lastError() const { return m_lastError; }

/* ===================================================================== */
/*  新增：编辑控制                                                        */
/* ===================================================================== */
void TreeWidget::setEditableAll(bool editable)
{
    // 遍历所有行（包括子行），统一设置 ItemIsEditable
    QList<QStandardItem *> stack;
    for (int i = 0; i < m_model->rowCount(); ++i)
        if (QStandardItem *it = m_model->item(i))
            stack.append(it);

    while (!stack.isEmpty()) {
        QStandardItem *it = stack.takeFirst();
        it->setEditable(editable);
        for (int i = 0; i < it->rowCount(); ++i)
            if (QStandardItem *c = it->child(i))
                stack.append(c);
    }
    // 若当前有编辑器打开，立即关闭
    if (!editable)
        closePersistentEditor(currentIndex());
}

void TreeWidget::setEditable(const QModelIndex &index, bool editable)
{
    if (!index.isValid()) return;
    if (QStandardItem *it = m_model->itemFromIndex(index))
        it->setEditable(editable);
}

bool TreeWidget::isEditable(const QModelIndex &index) const
{
    if (!index.isValid()) return false;
    if (QStandardItem *it = m_model->itemFromIndex(index))
        return it->isEditable();
    return false;
}

/* ===================================================================== */
/*  新增：点击整行展开/缩回                                               */
/* ===================================================================== */
void TreeWidget::setClickRowToExpand(bool enable)
{
    m_clickRowToExpand = enable;
    if (enable)
        setExpandsOnDoubleClick(false);  // 双击不再展开，避免与"点击整行"叠加
}

bool TreeWidget::clickRowToExpand() const { return m_clickRowToExpand; }

void TreeWidget::mousePressEvent(QMouseEvent *e)
{
    // 只在左键按下、且启用了"点击整行展开/缩回"时处理
    if (m_clickRowToExpand && e->button() == Qt::LeftButton) {
        const QModelIndex idx = indexAt(e->pos());
        if (idx.isValid() && m_model->hasChildren(idx)) {
            // 区分点击区域：如果点在勾选框上，让委托去处理勾选，不展开
            bool onCheckBox = false;
            if (idx.data(Qt::CheckStateRole).isValid()) {
                const QRect rect = visualRect(idx);
                const int cbSize = m_style->checkBoxSize();
                const QRect cbRect(rect.left() + 4,
                                   rect.center().y() - cbSize / 2,
                                   cbSize, cbSize);
                if (cbRect.contains(e->pos()))
                    onCheckBox = true;
            }
            if (!onCheckBox) {
                // 切换展开/缩回，并消费事件避免 QTreeView 默认行为重复处理
                setExpanded(idx, !isExpanded(idx));
                e->accept();
                return;
            }
        }
    }
    QTreeView::mousePressEvent(e);
}
