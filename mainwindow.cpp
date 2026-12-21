#include "mainwindow.h"
#include "ui_mainwindow.h"
#include "gamewidget.h"

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new Ui::MainWindow)
{
    ui->setupUi(this);

    menuBar()->hide();
    statusBar()->hide();

    setWindowTitle(QStringLiteral("植物大战僵尸"));
    setCentralWidget(new GameWidget(this));
    setFixedSize(960, 720);
}

MainWindow::~MainWindow()
{
    delete ui;
}