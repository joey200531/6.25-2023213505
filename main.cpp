#include "mainwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("树形结构管理器"));
    app.setApplicationVersion(QStringLiteral("1.0"));

    MainWindow window;
    window.show();
    return app.exec();
}
