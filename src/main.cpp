#include "MainWindow.h"

#include <QApplication>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("Autoportrait Warp");
    QApplication::setOrganizationName("Autoportrait");

    MainWindow window;
    window.show();
    return app.exec();
}
