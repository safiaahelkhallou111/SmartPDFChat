#include "authwindow.h"
#include "mainwindow.h"
#include "welcomewidget.h"
#include "logindialog.h"
#include "signupwidget.h"
#include "databasemanager.h"

#include <QApplication>
#include <QFile>
#include <QVBoxLayout>

AuthWindow::AuthWindow(QWidget *parent) : QDialog(parent)
{
    setMinimumSize(900, 700);
    setWindowTitle(QStringLiteral("SmartPDFChat | Auth"));

    loadUnifiedTheme();

    DatabaseManager *dbManager = new DatabaseManager(this);

    stackedWidget = new QStackedWidget(this);

    WelcomeWidget *welcome   = new WelcomeWidget(this);
    loginDialog              = new LoginDialog(this);
    signUpWidget             = new SignUpWidget(dbManager, this);

    stackedWidget->addWidget(welcome);      // 0
    stackedWidget->addWidget(loginDialog);  // 1
    stackedWidget->addWidget(signUpWidget); // 2

    connect(welcome,     &WelcomeWidget::getStartedClicked,
            this, [=]() { stackedWidget->setCurrentIndex(1); });

    connect(loginDialog, &LoginDialog::backToWelcome,
            this, [=]() { stackedWidget->setCurrentIndex(0); });

    connect(loginDialog, &LoginDialog::goToSignUp,
            this, [=]() { stackedWidget->setCurrentIndex(2); });

    connect(signUpWidget, &SignUpWidget::backRequested,
            this, [=]() { stackedWidget->setCurrentIndex(1); });

    connect(signUpWidget, &SignUpWidget::registrationFinished,
            this, [=]() { stackedWidget->setCurrentIndex(1); });

    // ── KEY FIX: open MainWindow (with sidebar) on successful login ──────────
    connect(loginDialog, &LoginDialog::loginSucceeded,
            this, &AuthWindow::onLoginSucceeded);

    QVBoxLayout *lay = new QVBoxLayout(this);
    lay->setContentsMargins(0, 0, 0, 0);
    lay->addWidget(stackedWidget, 1);

    showMaximized();
}

void AuthWindow::onLoginSucceeded(const QString &username)
{
    // Create the main window with sidebar + dashboard
    MainWindow *mainWin = new MainWindow();
    mainWin->setUser(username);
    mainWin->showMaximized();

    // Close the auth dialog without destroying the app
    hide();

    // When the main window closes, quit the application
    connect(mainWin, &QObject::destroyed,
            qApp,   &QApplication::quit);
}

void AuthWindow::loadUnifiedTheme()
{
    QFile file(QStringLiteral(":/style.qss"));
    if (!file.open(QFile::ReadOnly))
    {
        qWarning("Could not open style.qss");
        return;
    }
    qApp->setStyleSheet(QString::fromUtf8(file.readAll()));
    file.close();
}
