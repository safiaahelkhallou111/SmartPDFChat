#ifndef SIGNUPWIDGET_H
#define SIGNUPWIDGET_H

#include <QWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>

class DatabaseManager;

class SignUpWidget : public QWidget {
    Q_OBJECT

public:
    explicit SignUpWidget(DatabaseManager *dbManager, QWidget *parent = nullptr);

signals:
    void registrationFinished();
    void backRequested();

private slots:
    void onSignUpClicked();
    void onBackClicked();

private:
    void setupUI();
    bool validateFields();

    DatabaseManager *dbManager;

    // UI Components
    QLineEdit *fullNameField;
    QLineEdit *emailField;
    QLineEdit *usernameField;
    QLineEdit *passwordField;
    QPushButton *signUpButton;
    QPushButton *backButton;
    QLabel *titleLabel;
    QLabel *subtitleLabel;
    QLabel *errorLabel;
};

#endif
