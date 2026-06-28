#ifndef TREEMODEL_H
#define TREEMODEL_H

#include <QAbstractItemModel>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>

#include "treeitem.h"

class TreeModel : public QAbstractItemModel
{
    Q_OBJECT

public:
    explicit TreeModel(QObject *parent = nullptr);
    ~TreeModel() override;

    // QAbstractItemModel interface
    QModelIndex index(int row, int column,
                      const QModelIndex &parent = QModelIndex()) const override;
    QModelIndex parent(const QModelIndex &index) const override;
    int rowCount(const QModelIndex &parent = QModelIndex()) const override;
    int columnCount(const QModelIndex &parent = QModelIndex()) const override;
    QVariant data(const QModelIndex &index, int role = Qt::DisplayRole) const override;
    bool setData(const QModelIndex &index, const QVariant &value,
                 int role = Qt::EditRole) override;
    Qt::ItemFlags flags(const QModelIndex &index) const override;
    QVariant headerData(int section, Qt::Orientation orientation,
                        int role = Qt::DisplayRole) const override;

    // Tree operations
    QModelIndex addItem(const QModelIndex &parentIndex, const QString &name,
                        TreeItem::NodeType type = TreeItem::Leaf);
    bool removeItem(const QModelIndex &index);
    void clearAll();

    // File I/O
    bool loadFromJson(const QString &filePath);
    bool saveToJson(const QString &filePath) const;

    TreeItem *itemFromIndex(const QModelIndex &index) const;

signals:
    void treeModified();

private:
    void buildFromJson(const QJsonObject &json, TreeItem *parent);
    QJsonObject serializeItem(const TreeItem *item) const;

    TreeItem *m_invisibleRoot;
};

#endif // TREEMODEL_H
