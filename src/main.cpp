#include "MainWindow.h"
#include <QApplication>

int main(int argc, char **argv)
{
    QApplication app(argc, argv);
    app.setOrganizationName("CodePad");
    app.setApplicationName("CodePad");
    app.setApplicationVersion("0.4.0");
    MainWindow window;
    window.show();
    if (app.arguments().size() > 1)
        window.openFile(app.arguments().at(1));
    return app.exec();
}
