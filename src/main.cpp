#include "authwindow.h"
#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication a(argc, argv);

    // AuthWindow handles everything:
    // WelcomeWidget → LoginDialog → onLoginSucceeded → MainWindow (with sidebar)
    AuthWindow *authWindow = new AuthWindow();
    authWindow->show();

    return a.exec();
}
