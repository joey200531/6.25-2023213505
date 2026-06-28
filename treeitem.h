#ifndef TREEITEM_H
#define TREEITEM_H

#include <QString>
#include <QList>

class TreeItem
{
public:
    enum NodeType { Root, Folder, Leaf };

    explicit TreeItem(const QString &name = QString(),
                      NodeType type = Leaf,
                      TreeItem *parentItem = nullptr);
    ~TreeItem();

    void appendChild(TreeItem *child);
    TreeItem *takeChild(int row);
    TreeItem *child(int row) const;
    int childCount() const;
    int row() const;
    TreeItem *parentItem() const;

    QString name() const;
    void setName(const QString &name);

    NodeType nodeType() const;
    void setNodeType(NodeType type);

private:
    QString m_name;
    NodeType m_type;
    TreeItem *m_parent;
    QList<TreeItem *> m_children;
};

#endif // TREEITEM_H
