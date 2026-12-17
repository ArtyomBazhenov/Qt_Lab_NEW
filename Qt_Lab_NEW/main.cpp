#include "MainWindow.h"
#include "DatabaseManager.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char* argv[]) {
    QString pluginPath = "C:/Qt/Qt5.14.2/5.14.2/msvc2015_64/plugins";
    qputenv("QT_PLUGIN_PATH", pluginPath.toUtf8());

    QApplication a(argc, argv);
    MainWindow w;
    w.show();

    return a.exec();
}