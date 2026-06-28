#include "treeitem.h"

TreeItem::TreeItem(const QString &name, NodeType type, TreeItem *parentItem)
    : m_name(name)
    , m_type(type)
    , m_parent(parentItem)
{
}

TreeItem::~TreeItem()
{
    qDeleteAll(m_children);
}

void TreeItem::appendChild(TreeItem *child)
{
    m_children.append(child);
}

TreeItem *TreeItem::takeChild(int row)
{
    if (row < 0 || row >= m_children.size())
        return nullptr;
    return m_children.takeAt(row);
}

TreeItem *TreeItem::child(int row) const
{
    if (row < 0 || row >= m_children.size())
        return nullptr;
    return m_children.at(row);
}

int TreeItem::childCount() const
{
    return m_children.count();
}

int TreeItem::row() const
{
    if (m_parent)
        return m_parent->m_children.indexOf(const_cast<TreeItem *>(this));
    return 0;
}

TreeItem *TreeItem::parentItem() const
{
    return m_parent;
}

QString TreeItem::name() const
{
    return m_name;
}

void TreeItem::setName(const QString &name)
{
    m_name = name;
}

TreeItem::NodeType TreeItem::nodeType() const
{
    return m_type;
}

void TreeItem::setNodeType(NodeType type)
{
    m_type = type;
}
