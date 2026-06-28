#include "treemodel.h"
#include "treeitem.h"

#include <QIcon>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStyle>
#include <QApplication>

TreeModel::TreeModel(QObject *parent)
    : QAbstractItemModel(parent)
{
    m_invisibleRoot = new TreeItem("InvisibleRoot", TreeItem::Root, nullptr);
}

TreeModel::~TreeModel()
{
    delete m_invisibleRoot;
}

// ---------------------------------------------------------------------------
// QAbstractItemModel interface
// ---------------------------------------------------------------------------

TreeItem *TreeModel::itemFromIndex(const QModelIndex &index) const
{
    if (index.isValid())
        return static_cast<TreeItem *>(index.internalPointer());
    return m_invisibleRoot;
}

QModelIndex TreeModel::index(int row, int column, const QModelIndex &parent) const
{
    if (!hasIndex(row, column, parent))
        return QModelIndex();

    TreeItem *parentItem = itemFromIndex(parent);
    TreeItem *childItem = parentItem->child(row);
    if (childItem)
        return createIndex(row, column, childItem);
    return QModelIndex();
}

QModelIndex TreeModel::parent(const QModelIndex &index) const
{
    if (!index.isValid())
        return QModelIndex();

    TreeItem *childItem = itemFromIndex(index);
    TreeItem *parentItem = childItem->parentItem();

    if (!parentItem || parentItem == m_invisibleRoot)
        return QModelIndex();

    return createIndex(parentItem->row(), 0, parentItem);
}

int TreeModel::rowCount(const QModelIndex &parent) const
{
    TreeItem *parentItem = itemFromIndex(parent);
    return parentItem->childCount();
}

int TreeModel::columnCount(const QModelIndex & /*parent*/) const
{
    return 2;
}

QVariant TreeModel::data(const QModelIndex &index, int role) const
{
    if (!index.isValid())
        return QVariant();

    TreeItem *item = itemFromIndex(index);

    if (role == Qt::DisplayRole || role == Qt::EditRole) {
        if (index.column() == 0)
            return item->name();
        if (index.column() == 1) {
            switch (item->nodeType()) {
            case TreeItem::Root:   return QStringLiteral("根节点");
            case TreeItem::Folder: return QStringLiteral("文件夹");
            case TreeItem::Leaf:   return QStringLiteral("文件");
            }
        }
    }

    if (role == Qt::DecorationRole && index.column() == 0) {
        QStyle *style = QApplication::style();
        switch (item->nodeType()) {
        case TreeItem::Root:
            return style->standardIcon(QStyle::SP_ComputerIcon);
        case TreeItem::Folder:
            return style->standardIcon(QStyle::SP_DirIcon);
        case TreeItem::Leaf:
            return style->standardIcon(QStyle::SP_FileIcon);
        }
    }

    return QVariant();
}

bool TreeModel::setData(const QModelIndex &index, const QVariant &value, int role)
{
    if (!index.isValid() || role != Qt::EditRole || index.column() != 0)
        return false;

    TreeItem *item = itemFromIndex(index);
    QString newName = value.toString().trimmed();
    if (newName.isEmpty())
        return false;

    item->setName(newName);
    emit dataChanged(index, index, {Qt::DisplayRole, Qt::EditRole});
    emit treeModified();
    return true;
}

Qt::ItemFlags TreeModel::flags(const QModelIndex &index) const
{
    if (!index.isValid())
        return Qt::NoItemFlags;

    Qt::ItemFlags fl = Qt::ItemIsEnabled | Qt::ItemIsSelectable;
    if (index.column() == 0)
        fl |= Qt::ItemIsEditable;
    return fl;
}

QVariant TreeModel::headerData(int section, Qt::Orientation orientation, int role) const
{
    if (orientation != Qt::Horizontal || role != Qt::DisplayRole)
        return QVariant();

    if (section == 0)
        return QStringLiteral("节点名称");
    if (section == 1)
        return QStringLiteral("节点类型");
    return QVariant();
}

// ---------------------------------------------------------------------------
// Tree operations
// ---------------------------------------------------------------------------

QModelIndex TreeModel::addItem(const QModelIndex &parentIndex, const QString &name,
                               TreeItem::NodeType type)
{
    TreeItem *parentItem = itemFromIndex(parentIndex);
    if (!parentItem)
        return QModelIndex();

    int newRow = parentItem->childCount();
    beginInsertRows(parentIndex, newRow, newRow);
    TreeItem *newItem = new TreeItem(name, type, parentItem);
    parentItem->appendChild(newItem);
    endInsertRows();

    emit treeModified();
    return createIndex(newRow, 0, newItem);
}

bool TreeModel::removeItem(const QModelIndex &index)
{
    if (!index.isValid())
        return false;

    TreeItem *item = itemFromIndex(index);
    TreeItem *parentItem = item->parentItem();
    if (!parentItem)
        return false;

    int row = item->row();
    QModelIndex parentIndex = parent(index);

    beginRemoveRows(parentIndex, row, row);
    TreeItem *removed = parentItem->takeChild(row);
    delete removed;
    endRemoveRows();

    emit treeModified();
    return true;
}

void TreeModel::clearAll()
{
    if (m_invisibleRoot->childCount() == 0)
        return;

    beginResetModel();
    while (m_invisibleRoot->childCount() > 0) {
        TreeItem *item = m_invisibleRoot->takeChild(0);
        delete item;
    }
    endResetModel();

    emit treeModified();
}

// ---------------------------------------------------------------------------
// File I/O
// ---------------------------------------------------------------------------

bool TreeModel::loadFromJson(const QString &filePath)
{
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
        return false;

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(data, &error);
    if (error.error != QJsonParseError::NoError)
        return false;

    QJsonArray arr;
    if (doc.isArray()) {
        arr = doc.array();
    } else if (doc.isObject()) {
        arr.append(doc.object());
    } else {
        return false;
    }

    beginResetModel();
    // Clear existing tree
    while (m_invisibleRoot->childCount() > 0) {
        TreeItem *item = m_invisibleRoot->takeChild(0);
        delete item;
    }
    // Build from JSON
    for (const QJsonValue &val : arr) {
        if (val.isObject())
            buildFromJson(val.toObject(), m_invisibleRoot);
    }
    endResetModel();

    emit treeModified();
    return true;
}

bool TreeModel::saveToJson(const QString &filePath) const
{
    QJsonArray arr;
    for (int i = 0; i < m_invisibleRoot->childCount(); ++i) {
        arr.append(serializeItem(m_invisibleRoot->child(i)));
    }

    QJsonDocument doc(arr);
    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Text))
        return false;

    file.write(doc.toJson(QJsonDocument::Indented));
    file.close();
    return true;
}

void TreeModel::buildFromJson(const QJsonObject &json, TreeItem *parent)
{
    QString name = json.value("name").toString();
    QString typeStr = json.value("type").toString();

    TreeItem::NodeType type = TreeItem::Leaf;
    if (typeStr == "root")
        type = TreeItem::Root;
    else if (typeStr == "folder")
        type = TreeItem::Folder;

    auto *item = new TreeItem(name, type, parent);
    parent->appendChild(item);

    QJsonArray children = json.value("children").toArray();
    for (const QJsonValue &val : children) {
        if (val.isObject())
            buildFromJson(val.toObject(), item);
    }
}

QJsonObject TreeModel::serializeItem(const TreeItem *item) const
{
    QJsonObject obj;
    obj["name"] = item->name();

    switch (item->nodeType()) {
    case TreeItem::Root:   obj["type"] = "root";   break;
    case TreeItem::Folder: obj["type"] = "folder"; break;
    case TreeItem::Leaf:   obj["type"] = "leaf";   break;
    }

    if (item->childCount() > 0) {
        QJsonArray children;
        for (int i = 0; i < item->childCount(); ++i) {
            children.append(serializeItem(item->child(i)));
        }
        obj["children"] = children;
    }

    return obj;
}
