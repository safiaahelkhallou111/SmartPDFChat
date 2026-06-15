#include "signupdialog.h"
#include <QFile>
#include <QGraphicsOpacityEffect>
#include <QFrame>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QTimer>
#include <QRegularExpressionValidator>

SignUpDialog::SignUpDialog(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet("background-color: #0a0e18;"); // Default background, can be overridden by QSS

    auto *root = new QHBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Left Side (Visuals)
    auto *leftPanel = new QFrame(this);
    leftPanel->setObjectName("loginLeftPanel");
    leftPanel->setStyleSheet(R"(
        QFrame#loginLeftPanel {
            background: qlineargradient(x1:0, y1:0, x2:0, y2:1,
                stop:0 rgba(108, 92, 231, 0.8),
                stop:1 rgba(162, 155, 254, 0.8));
            border-top-left-radius: 18px;
            border-bottom-left-radius: 18px;
        }
    )");

    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setAlignment(Qt::AlignCenter);
    leftLayout->setContentsMargins(40, 40, 40, 40);
    leftLayout->setSpacing(20);

    QLabel *illustrationLabel = new QLabel(leftPanel);
    QPixmap illustrationPx(":/assets/astronaut.png"); // Assuming you have an astronaut illustration
    if (!illustrationPx.isNull())
    {
        illustrationLabel->setPixmap(illustrationPx.scaled(200, 200, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }
    illustrationLabel->setAlignment(Qt::AlignCenter);

    QLabel *taglineLabel = new QLabel("Turn your ideas into reality.", leftPanel);
    taglineLabel->setObjectName("loginTagline");
    taglineLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold; text-align: center;");
    taglineLabel->setWordWrap(true);
    taglineLabel->setAlignment(Qt::AlignCenter);

    leftLayout->addWidget(illustrationLabel);
    leftLayout->addWidget(taglineLabel);

    // Right Side (Form)
    auto *rightPanel = new QFrame(this);
    rightPanel->setObjectName("loginRightPanel");
    rightPanel->setStyleSheet(R"(
        QFrame#loginRightPanel {
            background-color: rgba(18, 18, 18, 0.92);
            border-top-right-radius: 18px;
            border-bottom-right-radius: 18px;
        }
    )");

    auto *cardLayout = new QVBoxLayout(rightPanel);
    cardLayout->setContentsMargins(30, 30, 30, 30);
    cardLayout->setSpacing(12);

    QLabel *header = new QLabel("Create an Account", rightPanel);
    header->setObjectName("loginTitle");
    header->setAlignment(Qt::AlignCenter);
    cardLayout->addWidget(header);
    cardLayout->addSpacing(10);

    usernameField = new QLineEdit(rightPanel);
    usernameField->setObjectName("authField");
    usernameField->setPlaceholderText("Email or Username");
    usernameField->setValidator(new QRegularExpressionValidator(QRegularExpression("^[a-zA-Z0-9_.-]+@[a-zA-Z0-9.-]+\\.com$"), this));

    passwordField = new QLineEdit(rightPanel);
    passwordField->setObjectName("authField");
    passwordField->setPlaceholderText("Password");
    passwordField->setEchoMode(QLineEdit::Password);

    confirmPasswordField = new QLineEdit(rightPanel);
    confirmPasswordField->setObjectName("authField");
    confirmPasswordField->setPlaceholderText("Confirm Password");
    confirmPasswordField->setEchoMode(QLineEdit::Password);

    signUpButton = new QPushButton("Sign Up", rightPanel);
    signUpButton->setObjectName("primaryButton");
    signUpButton->setCursor(Qt::PointingHandCursor);
    signUpButton->setMinimumHeight(44);

    errorLabel = new QLabel(rightPanel);
    errorLabel->setObjectName("authError");
    errorLabel->setText(QString());
    errorLabel->setWordWrap(true);
    errorLabel->setVisible(false);

    cardLayout->addWidget(usernameField);
    cardLayout->addWidget(passwordField);
    cardLayout->addWidget(confirmPasswordField);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(errorLabel);
    cardLayout->addWidget(signUpButton);
    cardLayout->addStretch();

    backToLoginButton = new QPushButton("Already have an account? Login", rightPanel);
    backToLoginButton->setObjectName("flatButton"); // You might want to define this style in QSS
    backToLoginButton->setCursor(Qt::PointingHandCursor);
    cardLayout->addWidget(backToLoginButton, 0, Qt::AlignCenter);

    root->addWidget(leftPanel, 1);
    root->addWidget(rightPanel, 1);

    connect(signUpButton, &QPushButton::clicked, this, &SignUpDialog::handleSignUp);
    connect(backToLoginButton, &QPushButton::clicked, this, &SignUpDialog::backToLoginRequested);
}

void SignUpDialog::handleSignUp()
{
    errorLabel->setVisible(false);

    const QString u = usernameField->text().trimmed();
    const QString p = passwordField->text();
    const QString cp = confirmPasswordField->text();

    if (u.isEmpty() || p.isEmpty() || cp.isEmpty())
    {
        errorLabel->setText("Please fill in all fields.");
        errorLabel->setVisible(true);
        return;
    }

    if (p != cp)
    {
        errorLabel->setText("Passwords do not match.");
        errorLabel->setVisible(true);
        return;
    }

    if (db.userExists(u))
    {
        errorLabel->setText("Username already taken. Please choose another.");
        errorLabel->setVisible(true);
        return;
    }

    if (!db.insertUser(u, p))
    {
        errorLabel->setText("Registration failed. Please try again.");
        errorLabel->setVisible(true);
        return;
    }

    emit signUpSucceeded(u);
}

void SignUpDialog::loadTheme()
{
    QFile file(":/style.qss");
    if (!file.open(QFile::ReadOnly))
        return;
    setStyleSheet(styleSheet() + "\n" + QString::fromUtf8(file.readAll()));
    file.close();
}

void SignUpDialog::startEntranceAnimation(QWidget *card)
{
    // Animation logic can be similar to LoginDialog if needed, or omitted for simplicity
    // For split screen, you might animate the panels instead of a single card.
}
