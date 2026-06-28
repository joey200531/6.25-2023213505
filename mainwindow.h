#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>

class QTreeView;
class QLabel;
class TreeModel;
class TreeItem;

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void onAddNode();
    void onDeleteNode();
    void onClearAll();
    void onOpenFile();
    void onSaveFile();
    void onTreeContextMenu(const QPoint &pos);
    void onTreeModified();
    void onSelectionChanged();

private:
    void setupUI();
    void setupMenuBar();
    void setupToolBar();
    void setupStatusBar();
    void setupConnections();
    void expandAllItems();
    void updateStatusBarMessage(const QString &message);

    QTreeView *m_treeView;
    TreeModel *m_treeModel;
    QLabel *m_statusLabel;
    QString m_currentFile;
};

#endif // MAINWINDOW_H
