#include "mainwindow.h"
#include "treemodel.h"
#include "treeitem.h"

#include <QTreeView>
#include <QMenuBar>
#include <QToolBar>
#include <QStatusBar>
#include <QFileDialog>
#include <QMessageBox>
#include <QInputDialog>
#include <QMenu>
#include <QAction>
#include <QHeaderView>
#include <QApplication>
#include <QStyle>
#include <QFileInfo>
#include <QDir>
#include <QLabel>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , m_treeView(nullptr)
    , m_treeModel(nullptr)
    , m_statusLabel(nullptr)
{
    setWindowTitle(QStringLiteral("树形结构管理器"));
    resize(900, 600);

    setupUI();
    setupMenuBar();
    setupToolBar();
    setupStatusBar();
    setupConnections();

    // Create a default tree with sample data so the user sees something
    // immediately
    auto rootIdx = m_treeModel->addItem(QModelIndex(),
        QStringLiteral("项目根节点"), TreeItem::Root);
    auto srcIdx = m_treeModel->addItem(rootIdx,
        QStringLiteral("源代码"), TreeItem::Folder);
    auto docIdx = m_treeModel->addItem(rootIdx,
        QStringLiteral("文档"), TreeItem::Folder);
    auto resIdx = m_treeModel->addItem(rootIdx,
        QStringLiteral("资源文件"), TreeItem::Folder);

    m_treeModel->addItem(srcIdx, QStringLiteral("main.cpp"), TreeItem::Leaf);
    m_treeModel->addItem(srcIdx, QStringLiteral("utils.cpp"), TreeItem::Leaf);
    m_treeModel->addItem(srcIdx, QStringLiteral("utils.h"), TreeItem::Leaf);

    m_treeModel->addItem(docIdx, QStringLiteral("readme.md"), TreeItem::Leaf);
    m_treeModel->addItem(docIdx, QStringLiteral("api文档.txt"), TreeItem::Leaf);

    m_treeModel->addItem(resIdx, QStringLiteral("icon.png"), TreeItem::Leaf);
    m_treeModel->addItem(resIdx, QStringLiteral("config.json"), TreeItem::Leaf);

    expandAllItems();
    updateStatusBarMessage(QStringLiteral("已加载默认示例数据"));
}

MainWindow::~MainWindow() = default;

// ---------------------------------------------------------------------------
// Setup
// ---------------------------------------------------------------------------

void MainWindow::setupUI()
{
    m_treeModel = new TreeModel(this);

    m_treeView = new QTreeView(this);
    m_treeView->setModel(m_treeModel);
    m_treeView->setEditTriggers(QAbstractItemView::DoubleClicked
                                | QAbstractItemView::EditKeyPressed);
    m_treeView->setContextMenuPolicy(Qt::CustomContextMenu);
    m_treeView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_treeView->setAnimated(true);
    m_treeView->setIndentation(20);
    m_treeView->setUniformRowHeights(true);
    m_treeView->setAlternatingRowColors(true);
    m_treeView->setSortingEnabled(false);
    m_treeView->header()->setStretchLastSection(true);
    m_treeView->header()->setSectionResizeMode(0, QHeaderView::Stretch);

    setCentralWidget(m_treeView);
}

void MainWindow::setupMenuBar()
{
    // ---- File menu ----
    QMenu *fileMenu = menuBar()->addMenu(QStringLiteral("文件(&F)"));

    QAction *openAct = fileMenu->addAction(
        style()->standardIcon(QStyle::SP_DialogOpenButton),
        QStringLiteral("打开(&O)..."));
    openAct->setShortcut(QKeySequence::Open);

    QAction *saveAct = fileMenu->addAction(
        style()->standardIcon(QStyle::SP_DialogSaveButton),
        QStringLiteral("保存(&S)..."));
    saveAct->setShortcut(QKeySequence::Save);

    fileMenu->addSeparator();

    QAction *exitAct = fileMenu->addAction(QStringLiteral("退出(&X)"));
    exitAct->setShortcut(QKeySequence::Quit);

    // ---- Edit menu ----
    QMenu *editMenu = menuBar()->addMenu(QStringLiteral("编辑(&E)"));

    QAction *addAct = editMenu->addAction(
        style()->standardIcon(QStyle::SP_FileDialogNewFolder),
        QStringLiteral("添加节点(&A)..."));
    addAct->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_N));

    QAction *deleteAct = editMenu->addAction(
        style()->standardIcon(QStyle::SP_TrashIcon),
        QStringLiteral("删除节点(&D)"));
    deleteAct->setShortcut(QKeySequence::Delete);

    editMenu->addSeparator();

    QAction *clearAct = editMenu->addAction(
        style()->standardIcon(QStyle::SP_DialogCloseButton),
        QStringLiteral("清空所有(&C)"));

    // Store actions for later toolbar lookup
    openAct->setObjectName(QStringLiteral("actOpen"));
    saveAct->setObjectName(QStringLiteral("actSave"));
    addAct->setObjectName(QStringLiteral("actAdd"));
    deleteAct->setObjectName(QStringLiteral("actDelete"));
    clearAct->setObjectName(QStringLiteral("actClear"));
    exitAct->setObjectName(QStringLiteral("actExit"));

    // Connect
    connect(openAct,  &QAction::triggered, this, &MainWindow::onOpenFile);
    connect(saveAct,  &QAction::triggered, this, &MainWindow::onSaveFile);
    connect(addAct,   &QAction::triggered, this, &MainWindow::onAddNode);
    connect(deleteAct,&QAction::triggered, this, &MainWindow::onDeleteNode);
    connect(clearAct, &QAction::triggered, this, &MainWindow::onClearAll);
    connect(exitAct,  &QAction::triggered, this, &QWidget::close);
}

void MainWindow::setupToolBar()
{
    QToolBar *toolbar = addToolBar(QStringLiteral("工具栏"));
    toolbar->setMovable(false);
    toolbar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);

    QAction *openAct = findChild<QAction *>(QStringLiteral("actOpen"));
    QAction *saveAct = findChild<QAction *>(QStringLiteral("actSave"));
    QAction *addAct  = findChild<QAction *>(QStringLiteral("actAdd"));
    QAction *delAct  = findChild<QAction *>(QStringLiteral("actDelete"));
    QAction *clrAct  = findChild<QAction *>(QStringLiteral("actClear"));

    if (openAct) toolbar->addAction(openAct);
    if (saveAct) toolbar->addAction(saveAct);
    toolbar->addSeparator();
    if (addAct)  toolbar->addAction(addAct);
    if (delAct)  toolbar->addAction(delAct);
    if (clrAct)  toolbar->addAction(clrAct);
}

void MainWindow::setupStatusBar()
{
    m_statusLabel = new QLabel(this);
    statusBar()->addWidget(m_statusLabel, 1);
    updateStatusBarMessage(QStringLiteral("就绪"));
}

void MainWindow::setupConnections()
{
    connect(m_treeView, &QTreeView::customContextMenuRequested,
            this, &MainWindow::onTreeContextMenu);
    connect(m_treeModel, &TreeModel::treeModified,
            this, &MainWindow::onTreeModified);
    connect(m_treeView->selectionModel(), &QItemSelectionModel::selectionChanged,
            this, &MainWindow::onSelectionChanged);
}

// ---------------------------------------------------------------------------
// Slots
// ---------------------------------------------------------------------------

void MainWindow::onAddNode()
{
    QModelIndex current = m_treeView->currentIndex();
    if (!current.isValid())
        current = QModelIndex();

    // Ask for name
    bool ok = false;
    QString name = QInputDialog::getText(this,
        QStringLiteral("添加节点"),
        QStringLiteral("节点名称："),
        QLineEdit::Normal,
        QStringLiteral("新节点"),
        &ok);
    if (!ok || name.trimmed().isEmpty())
        return;

    // Ask for type
    QStringList types;
    types << QStringLiteral("根节点 (Root)")
          << QStringLiteral("文件夹 (Folder)")
          << QStringLiteral("文件 (Leaf)");

    QString selectedType = QInputDialog::getItem(this,
        QStringLiteral("节点类型"),
        QStringLiteral("请选择节点类型："),
        types,
        2,  // default: Leaf
        false,
        &ok);
    if (!ok)
        return;

    TreeItem::NodeType typeEnum = TreeItem::Leaf;
    if (selectedType == types[0]) typeEnum = TreeItem::Root;
    else if (selectedType == types[1]) typeEnum = TreeItem::Folder;

    QModelIndex newIdx = m_treeModel->addItem(current, name.trimmed(), typeEnum);
    if (newIdx.isValid()) {
        m_treeView->setCurrentIndex(newIdx);
        m_treeView->expand(current);
        updateStatusBarMessage(QStringLiteral("已添加节点: %1").arg(name.trimmed()));
    }
}

void MainWindow::onDeleteNode()
{
    QModelIndex current = m_treeView->currentIndex();
    if (!current.isValid()) {
        QMessageBox::information(this,
            QStringLiteral("删除节点"),
            QStringLiteral("请先选中要删除的节点。"));
        return;
    }

    TreeItem *item = m_treeModel->itemFromIndex(current);
    QString itemName = item->name();
    int totalChildren = item->childCount();

    QString msg = QStringLiteral("确定要删除节点 \"%1\" 吗？").arg(itemName);
    if (totalChildren > 0) {
        msg += QStringLiteral("\n该操作将同时删除其 %1 个子节点。").arg(totalChildren);
    }

    QMessageBox::StandardButton reply = QMessageBox::question(this,
        QStringLiteral("确认删除"),
        msg,
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
        return;

    if (m_treeModel->removeItem(current)) {
        updateStatusBarMessage(QStringLiteral("已删除节点: %1").arg(itemName));
    }
}

void MainWindow::onClearAll()
{
    if (m_treeModel->rowCount() == 0) {
        QMessageBox::information(this,
            QStringLiteral("清空树结构"),
            QStringLiteral("当前树结构已为空。"));
        return;
    }

    QMessageBox::StandardButton reply = QMessageBox::warning(this,
        QStringLiteral("确认清空"),
        QStringLiteral("确定要清空整个树结构吗？\n此操作不可撤销！"),
        QMessageBox::Yes | QMessageBox::No,
        QMessageBox::No);

    if (reply != QMessageBox::Yes)
        return;

    m_treeModel->clearAll();
    updateStatusBarMessage(QStringLiteral("已清空所有节点"));
}

void MainWindow::onOpenFile()
{
    QString filePath = QFileDialog::getOpenFileName(this,
        QStringLiteral("打开树结构文件"),
        QString(),
        QStringLiteral("JSON 文件 (*.json);;所有文件 (*)"));

    if (filePath.isEmpty())
        return;

    if (m_treeModel->loadFromJson(filePath)) {
        m_currentFile = filePath;
        expandAllItems();
        updateStatusBarMessage(QStringLiteral("已加载: %1").arg(
            QFileInfo(filePath).fileName()));
    } else {
        QMessageBox::warning(this,
            QStringLiteral("打开失败"),
            QStringLiteral("无法读取或解析文件:\n%1").arg(filePath));
    }
}

void MainWindow::onSaveFile()
{
    QString filePath = QFileDialog::getSaveFileName(this,
        QStringLiteral("保存树结构文件"),
        m_currentFile.isEmpty()
            ? QDir::currentPath() + QStringLiteral("/tree_data.json")
            : m_currentFile,
        QStringLiteral("JSON 文件 (*.json);;所有文件 (*)"));

    if (filePath.isEmpty())
        return;

    if (m_treeModel->saveToJson(filePath)) {
        m_currentFile = filePath;
        updateStatusBarMessage(QStringLiteral("已保存: %1").arg(
            QFileInfo(filePath).fileName()));
    } else {
        QMessageBox::warning(this,
            QStringLiteral("保存失败"),
            QStringLiteral("无法写入文件:\n%1").arg(filePath));
    }
}

void MainWindow::onTreeContextMenu(const QPoint &pos)
{
    QModelIndex index = m_treeView->indexAt(pos);

    QMenu menu(this);
    menu.setTitle(QStringLiteral("节点操作"));

    // "添加子节点"
    QAction *addAct = menu.addAction(
        style()->standardIcon(QStyle::SP_FileDialogNewFolder),
        QStringLiteral("添加子节点..."));
    addAct->setData(QVariant::fromValue(1));

    // "重命名"
    QAction *renameAct = menu.addAction(
        style()->standardIcon(QStyle::SP_FileIcon),
        QStringLiteral("重命名"));
    renameAct->setData(QVariant::fromValue(2));

    menu.addSeparator();

    // "删除节点"
    QAction *deleteAct = menu.addAction(
        style()->standardIcon(QStyle::SP_TrashIcon),
        QStringLiteral("删除节点"));
    deleteAct->setData(QVariant::fromValue(3));

    menu.addSeparator();

    // "清空所有"
    QAction *clearAct = menu.addAction(
        style()->standardIcon(QStyle::SP_DialogCloseButton),
        QStringLiteral("清空所有"));
    clearAct->setData(QVariant::fromValue(4));

    bool hasSelection = index.isValid();
    addAct->setEnabled(hasSelection);
    renameAct->setEnabled(hasSelection);
    deleteAct->setEnabled(hasSelection);

    QAction *chosen = menu.exec(m_treeView->viewport()->mapToGlobal(pos));
    if (!chosen)
        return;

    int actionType = chosen->data().toInt();

    switch (actionType) {
    case 1: // Add child
        m_treeView->setCurrentIndex(index);
        onAddNode();
        break;
    case 2: // Rename
        m_treeView->setCurrentIndex(index);
        m_treeView->edit(index);
        break;
    case 3: // Delete
        m_treeView->setCurrentIndex(index);
        onDeleteNode();
        break;
    case 4: // Clear all
        onClearAll();
        break;
    default:
        break;
    }
}

void MainWindow::onTreeModified()
{
    updateStatusBarMessage(QStringLiteral("树已修改"));
}

void MainWindow::onSelectionChanged()
{
    QModelIndex index = m_treeView->currentIndex();
    if (index.isValid()) {
        TreeItem *item = m_treeModel->itemFromIndex(index);
        QString typeStr;
        switch (item->nodeType()) {
        case TreeItem::Root:   typeStr = QStringLiteral("根节点"); break;
        case TreeItem::Folder: typeStr = QStringLiteral("文件夹"); break;
        case TreeItem::Leaf:   typeStr = QStringLiteral("文件");   break;
        }
        updateStatusBarMessage(QStringLiteral("已选中: %1  (%2, %3 个子节点)")
            .arg(item->name(), typeStr)
            .arg(item->childCount()));
    }
}

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

void MainWindow::expandAllItems()
{
    m_treeView->expandAll();
}

void MainWindow::updateStatusBarMessage(const QString &message)
{
    if (m_statusLabel)
        m_statusLabel->setText(message);
}
