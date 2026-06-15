#ifndef LOGINWIDGET_H
#define LOGINWIDGET_H

#include <QWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QPropertyAnimation>

class LoginWidget : public QWidget {
    Q_OBJECT
public:
    explicit LoginWidget(QWidget *parent = nullptr);

signals:
    void loginSucceeded(const QString &username);

private:
    void setupUI();
    void applyStyles();
    void startFloatingAnimation();

    QWidget *leftPanel;
    QWidget *rightPanel;
    QLabel *illustrationLabel;
    QLabel *titleLabel;
    QLabel *subtitleLabel;
    QLabel *formSubtitle;
    QLabel *bottomLink;
    QLineEdit *usernameEdit;
    QLineEdit *passwordEdit;
    QLineEdit *nameField;
    QLineEdit *emailEdit;
    QLineEdit *confirmPasswordField;
    QPushButton *loginButton;
    QPushButton *backButton;
    QPropertyAnimation *floatingAnimation = nullptr;

private slots:
    void toggleMode(bool isSignup);
};

#endif
