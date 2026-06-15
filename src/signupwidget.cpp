#include "signupwidget.h"
#include "databasemanager.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>

SignUpWidget::SignUpWidget(DatabaseManager *dbManager, QWidget *parent) 
    : QWidget(parent), dbManager(dbManager) {
    setupUI();
}

void SignUpWidget::setupUI() {
    // Main layout
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(100, 40, 100, 40);
    mainLayout->setSpacing(20);

    // Title and subtitle
    titleLabel = new QLabel("Create Account", this);
    titleLabel->setObjectName("loginTitle");
    titleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(titleLabel);

    subtitleLabel = new QLabel("Sign up to get started with SmartPDFChat", this);
    subtitleLabel->setObjectName("loginSubtitle");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    mainLayout->addWidget(subtitleLabel);

    // Form layout
    auto *formLayout = new QFormLayout();
    formLayout->setSpacing(15);
    formLayout->setContentsMargins(0, 30, 0, 0);

    // Full Name field
    fullNameField = new QLineEdit(this);
    fullNameField->setObjectName("authField");
    fullNameField->setPlaceholderText("Enter your full name");
    fullNameField->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    fullNameField->setMinimumHeight(52);
    formLayout->addRow("", fullNameField);

    // Email field
    emailField = new QLineEdit(this);
    emailField->setObjectName("authField");
    emailField->setPlaceholderText("Enter your email");
    emailField->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    emailField->setMinimumHeight(52);
    formLayout->addRow("", emailField);

    // Username field
    usernameField = new QLineEdit(this);
    usernameField->setObjectName("authField");
    usernameField->setPlaceholderText("Choose a username");
    usernameField->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    usernameField->setMinimumHeight(52);
    formLayout->addRow("", usernameField);

    // Password field
    passwordField = new QLineEdit(this);
    passwordField->setObjectName("authField");
    passwordField->setPlaceholderText("Create a password");
    passwordField->setEchoMode(QLineEdit::Password);
    passwordField->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    passwordField->setMinimumHeight(52);
    formLayout->addRow("", passwordField);

    mainLayout->addLayout(formLayout);

    // Error label
    errorLabel = new QLabel(this);
    errorLabel->setObjectName("authError");
    errorLabel->setAlignment(Qt::AlignCenter);
    errorLabel->setVisible(false);
    mainLayout->addWidget(errorLabel);

    // Buttons
    auto *buttonLayout = new QHBoxLayout();
    buttonLayout->setSpacing(10);

    signUpButton = new QPushButton("Sign Up", this);
    signUpButton->setObjectName("primaryButton");
    signUpButton->setMinimumHeight(52);
    signUpButton->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(signUpButton);

    backButton = new QPushButton("Back to Login", this);
    backButton->setObjectName("secondaryButton");
    backButton->setMinimumHeight(45);
    backButton->setCursor(Qt::PointingHandCursor);
    buttonLayout->addWidget(backButton);

    mainLayout->addLayout(buttonLayout);

    // Connect signals
    connect(signUpButton, &QPushButton::clicked, this, &SignUpWidget::onSignUpClicked);
    connect(backButton, &QPushButton::clicked, this, &SignUpWidget::onBackClicked);
}

bool SignUpWidget::validateFields() {
    const QString fullName = fullNameField->text().trimmed();
    const QString email = emailField->text().trimmed();
    const QString username = usernameField->text().trimmed();
    const QString password = passwordField->text();

    if (fullName.isEmpty()) {
        errorLabel->setText("Please enter your full name");
        errorLabel->setVisible(true);
        return false;
    }

    if (email.isEmpty()) {
        errorLabel->setText("Please enter your email");
        errorLabel->setVisible(true);
        return false;
    }

    if (username.isEmpty()) {
        errorLabel->setText("Please enter a username");
        errorLabel->setVisible(true);
        return false;
    }

    if (password.isEmpty()) {
        errorLabel->setText("Please enter a password");
        errorLabel->setVisible(true);
        return false;
    }

    if (password.length() < 6) {
        errorLabel->setText("Password must be at least 6 characters long");
        errorLabel->setVisible(true);
        return false;
    }

    errorLabel->setVisible(false);
    return true;
}

void SignUpWidget::onSignUpClicked() {
    if (!validateFields()) {
        return;
    }

    const QString fullName = fullNameField->text().trimmed();
    const QString email = emailField->text().trimmed();
    const QString username = usernameField->text().trimmed();
    const QString password = passwordField->text();

    if (dbManager->registerUser(username, password, email, fullName)) {
        emit registrationFinished();
    } else {
        errorLabel->setText("Registration failed. Username or email may already exist.");
        errorLabel->setVisible(true);
    }
}

void SignUpWidget::onBackClicked() {
    emit backRequested();
}
