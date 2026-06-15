#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QStackedWidget>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFrame>

#include "databasemanager.h"

class LoginDialog : public QWidget
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);

signals:
    void loginSucceeded(const QString &username);
    void goToSignUp();
    void backToWelcome();

private slots:
    void handleLogin();
    void handleSignIn();
    void switchToSignInPage();
    void switchToLoginPage();
    void onLoginEmailReturnPressed();
    void onSignInNameReturnPressed();
    void onSignInEmailReturnPressed();
    void onSignInPasswordReturnPressed();

private:
    void setupLoginPage();
    void setupSignInPage();
    bool validateLoginForm(QString &errorMsg);
    bool validateSignInForm(QString &errorMsg);
    void startEntranceAnimation(QWidget *card);
    void shakeWidget(QWidget *widget);
    void loadTheme();

    // Les Widgets
    QStackedWidget *stackedWidget;

    // Page Login
    QFrame *loginCard;
    QLabel *loginTitle;
    QLineEdit *loginEmailField;
    QLineEdit *loginPasswordField;
    QPushButton *loginButton;
    QLabel *loginErrorLabel;

    // Page Sign In
    QFrame *signInCard;
    QLabel *signInTitle;
    QLineEdit *signInNameField;
    QLineEdit *signInEmailField;
    QLineEdit *signInPasswordField;
    QLineEdit *signInConfirmPasswordField;
    QPushButton *signInButton;
    QLabel *signInErrorLabel;

    DatabaseManager db;
};

#endif
