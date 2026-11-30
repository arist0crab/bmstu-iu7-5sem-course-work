#include "mainwindow.hpp"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setApplicationName("Конструктор 3D");
    MainWindow window;
    window.show();
    return app.exec();
}
