#include "MainWindow.h"
#include "DatabaseManager.h"
#include <QApplication>
#include <QDebug>

int main(int argc, char* argv[]) {
    QApplication a(argc, argv);

    DatabaseManager db("shapes.sqlite");
    if (!db.isConnected()) {
        qCritical() << "DB not available, exit.";
        return -1;
    }

    MainWindow w;
    w.show();

    return a.exec();
}