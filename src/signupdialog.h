#ifndef SIGNUPDIALOG_H
#define SIGNUPDIALOG_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>

#include "databasemanager.h"

class SignUpDialog : public QWidget
{
    Q_OBJECT

public:
    explicit SignUpDialog(QWidget *parent = nullptr);

signals:
    void signUpSucceeded(const QString &username);
    void backToLoginRequested();

private slots:
    void handleSignUp();

private:
    void loadTheme();
    void startEntranceAnimation(QWidget *card);

    QLineEdit *usernameField;
    QLineEdit *passwordField;
    QLineEdit *confirmPasswordField;
    QPushButton *signUpButton;
    QLabel *errorLabel;
    QPushButton *backToLoginButton;

    DatabaseManager db;
};

#endif // SIGNUPDIALOG_H
