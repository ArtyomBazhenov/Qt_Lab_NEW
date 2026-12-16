#pragma once

#include <QtWidgets/QMainWindow>
#include "ui_MainWindow.h"

#include <QGraphicsScene>
#include <QGraphicsView>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindowClass; };
QT_END_NAMESPACE

class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget* parent = nullptr);
    ~MainWindow();

private:
    Ui::MainWindowClass* ui;
    QGraphicsScene* scene;
    QGraphicsView* view;
};