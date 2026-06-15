#pragma once

#include <QDialog>
#include <QStackedWidget>
#include <QString>

class LoginDialog;
class SignUpWidget;

class AuthWindow : public QDialog
{
    Q_OBJECT

public:
    explicit AuthWindow(QWidget *parent = nullptr);

private slots:
    // Opens MainWindow and hides AuthWindow
    void onLoginSucceeded(const QString &username);

private:
    QStackedWidget *stackedWidget = nullptr;
    LoginDialog    *loginDialog   = nullptr;
    SignUpWidget   *signUpWidget  = nullptr;

    void loadUnifiedTheme();
};
