#include "logindialog.h"
#include <QFile>
#include <QGraphicsOpacityEffect>
#include <QPropertyAnimation>
#include <QEasingCurve>
#include <QTimer>

LoginDialog::LoginDialog(QWidget *parent) : QWidget(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setObjectName("loginDialog");

    // Main vertical layout for centering the forms
    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // Form container (centered)
    auto *formContainer = new QWidget(this);
    formContainer->setObjectName("formPanel");
    auto *formOuterLayout = new QVBoxLayout(formContainer);
    formOuterLayout->setContentsMargins(50, 0, 50, 0);

    // Create the stacked widget for switching between login and sign-in pages
    stackedWidget = new QStackedWidget(formContainer);
    stackedWidget->setObjectName("formsStackedWidget");

    // Setup login page
    setupLoginPage();
    stackedWidget->addWidget(loginCard); // Page 0: Login

    // Setup sign-in page
    setupSignInPage();
    stackedWidget->addWidget(signInCard); // Page 1: Sign In

    // Set default to login page
    stackedWidget->setCurrentIndex(0);

    formOuterLayout->addStretch();
    formOuterLayout->addWidget(stackedWidget, 0, Qt::AlignHCenter);
    formOuterLayout->addStretch();

    // Center the form container vertically and horizontally
    root->addStretch();
    root->addWidget(formContainer, 0, Qt::AlignCenter);
    root->addStretch();

    // Connect navigation signals
    connect(loginButton, &QPushButton::clicked, this, &LoginDialog::handleLogin);
    connect(loginEmailField, &QLineEdit::returnPressed, this, &LoginDialog::onLoginEmailReturnPressed);
    connect(loginPasswordField, &QLineEdit::returnPressed, this, &LoginDialog::handleLogin);

    connect(signInButton, &QPushButton::clicked, this, &LoginDialog::handleSignIn);
    connect(signInNameField, &QLineEdit::returnPressed, this, &LoginDialog::onSignInNameReturnPressed);
    connect(signInEmailField, &QLineEdit::returnPressed, this, &LoginDialog::onSignInEmailReturnPressed);
    connect(signInPasswordField, &QLineEdit::returnPressed, this, &LoginDialog::onSignInPasswordReturnPressed);
    connect(signInConfirmPasswordField, &QLineEdit::returnPressed, this, &LoginDialog::handleSignIn);

    // Start entrance animation
    QTimer::singleShot(100, this, [this]()
                       {
        startEntranceAnimation(loginCard);
        startEntranceAnimation(signInCard); });
}

// ============================================================================
// LOGIN PAGE SETUP
// ============================================================================
void LoginDialog::setupLoginPage()
{
    loginCard = new QFrame(this);
    loginCard->setObjectName("loginCard");
    loginCard->setStyleSheet("QFrame#loginCard { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #0a0e18, stop:0.3 #0f172a1, stop:0.7 #1e293b, stop:1 #0a0e18); border: 1px solid rgba(255, 255, 255, 0.1); border-radius: 16px; padding: 32px 24px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.15); }");
    auto *cardLayout = new QVBoxLayout(loginCard);
    cardLayout->setContentsMargins(30, 40, 30, 40);
    cardLayout->setSpacing(15);

    // Title
    loginTitle = new QLabel("PRIVATE AI <span style='color:#4f8ef7;'>ACCESS</span>", loginCard);
    loginTitle->setObjectName("loginTitle");
    loginTitle->setAlignment(Qt::AlignCenter);

    // Email field
    loginEmailField = new QLineEdit(loginCard);
    loginEmailField->setObjectName("authField");
    loginEmailField->setPlaceholderText("Email");

    // Password field
    loginPasswordField = new QLineEdit(loginCard);
    loginPasswordField->setObjectName("authField");
    loginPasswordField->setPlaceholderText("Password");
    loginPasswordField->setEchoMode(QLineEdit::Password);

    // Error label
    loginErrorLabel = new QLabel(loginCard);
    loginErrorLabel->setObjectName("authError");
    loginErrorLabel->setVisible(false);

    // Login button
    loginButton = new QPushButton("Login", loginCard);
    loginButton->setObjectName("primaryButton");

    // Links layout
    auto *linksLayout = new QVBoxLayout();
    linksLayout->setSpacing(6);
    linksLayout->setContentsMargins(0, 0, 0, 0);

    auto *signInLink = new QPushButton("I don't have an account", loginCard);
    signInLink->setObjectName("linkButton");

    auto *backToWelcomeLink = new QPushButton("← Back to Welcome", loginCard);
    backToWelcomeLink->setObjectName("linkButton");

    linksLayout->addWidget(signInLink, 0, Qt::AlignCenter);
    linksLayout->addWidget(backToWelcomeLink, 0, Qt::AlignCenter);

    // Add widgets to layout
    cardLayout->addWidget(loginTitle);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(loginEmailField);
    cardLayout->addWidget(loginPasswordField);
    cardLayout->addWidget(loginErrorLabel);
    cardLayout->addWidget(loginButton);
    cardLayout->addSpacing(5);
    cardLayout->addLayout(linksLayout);
    cardLayout->addStretch();

    // Connect navigation links
    connect(signInLink, &QPushButton::clicked, this, &LoginDialog::switchToSignInPage);
    connect(backToWelcomeLink, &QPushButton::clicked, this, &LoginDialog::backToWelcome);
}

// ============================================================================
// SIGN IN PAGE SETUP
// ============================================================================
void LoginDialog::setupSignInPage()
{
    signInCard = new QFrame(this);
    signInCard->setObjectName("signInCard");
    signInCard->setStyleSheet("QFrame#signInCard { background: qlineargradient(x1:0, y1:0, x2:1, y2:1, stop:0 #0a0e18, stop:0.3 #0f172a1, stop:0.7 #1e293b, stop:1 #0a0e18); border: 1px solid rgba(255, 255, 255, 0.1); border-radius: 16px; padding: 32px 24px; box-shadow: 0 8px 32px rgba(0, 0, 0, 0.15); }");
    auto *cardLayout = new QVBoxLayout(signInCard);
    cardLayout->setContentsMargins(30, 40, 30, 40);
    cardLayout->setSpacing(15);

    // Title
    signInTitle = new QLabel("CREATE YOUR ACCOUNT", signInCard);
    signInTitle->setObjectName("signInTitle");
    signInTitle->setAlignment(Qt::AlignCenter);

    // Name field
    signInNameField = new QLineEdit(signInCard);
    signInNameField->setObjectName("authField");
    signInNameField->setPlaceholderText("Full Name");

    // Email field
    signInEmailField = new QLineEdit(signInCard);
    signInEmailField->setObjectName("authField");
    signInEmailField->setPlaceholderText("Email");

    // Password field
    signInPasswordField = new QLineEdit(signInCard);
    signInPasswordField->setObjectName("authField");
    signInPasswordField->setPlaceholderText("Password");
    signInPasswordField->setEchoMode(QLineEdit::Password);

    // Confirm Password field
    signInConfirmPasswordField = new QLineEdit(signInCard);
    signInConfirmPasswordField->setObjectName("authField");
    signInConfirmPasswordField->setPlaceholderText("Confirm Password");
    signInConfirmPasswordField->setEchoMode(QLineEdit::Password);

    // Error label
    signInErrorLabel = new QLabel(signInCard);
    signInErrorLabel->setObjectName("authError");
    signInErrorLabel->setVisible(false);

    // Sign In button
    signInButton = new QPushButton("Create Account", signInCard);
    signInButton->setObjectName("primaryButton");

    // Link to go back to login
    auto *backLinkLayout = new QHBoxLayout();
    backLinkLayout->addStretch();
    auto *backLink = new QPushButton("Already have an account?", signInCard);
    backLink->setObjectName("linkButton"); // Custom style for link-like appearance
    backLinkLayout->addWidget(backLink);
    backLinkLayout->addStretch();

    // Add widgets to layout
    cardLayout->addWidget(signInTitle);
    cardLayout->addSpacing(10);
    cardLayout->addWidget(signInNameField);
    cardLayout->addWidget(signInEmailField);
    cardLayout->addWidget(signInPasswordField);
    cardLayout->addWidget(signInConfirmPasswordField);
    cardLayout->addWidget(signInErrorLabel);
    cardLayout->addWidget(signInButton);
    cardLayout->addSpacing(5);
    cardLayout->addLayout(backLinkLayout);
    cardLayout->addStretch();

    // Connect the back link
    connect(backLink, &QPushButton::clicked, this, &LoginDialog::switchToLoginPage);
}

// ============================================================================
// LOGIN PAGE HANDLERS
// ============================================================================
void LoginDialog::handleLogin()
{
    loginErrorLabel->setVisible(false);

    QString errorMsg;
    if (!validateLoginForm(errorMsg))
    {
        loginErrorLabel->setText(errorMsg);
        loginErrorLabel->setVisible(true);
        shakeWidget(loginCard);
        return;
    }

    const QString email = loginEmailField->text().trimmed();
    const QString password = loginPasswordField->text();

    // Check credentials against database
    if (!db.checkCredentials(email, password))
    {
        loginErrorLabel->setText("Invalid credentials. Please try again.");
        loginErrorLabel->setVisible(true);
        shakeWidget(loginCard);
        return;
    }

    // Emit success signal with email or username
    emit loginSucceeded(email);
}

bool LoginDialog::validateLoginForm(QString &errorMsg)
{
    const QString email = loginEmailField->text().trimmed();
    const QString password = loginPasswordField->text();

    if (email.isEmpty())
    {
        errorMsg = "Please enter your email.";
        return false;
    }

    if (password.isEmpty())
    {
        errorMsg = "Please enter your password.";
        return false;
    }

    // Strictly require a @gmail.com address
    if (!email.endsWith("@gmail.com", Qt::CaseInsensitive))
    {
        errorMsg = "Only @gmail.com addresses are accepted.";
        return false;
    }

    return true;
}

void LoginDialog::switchToSignInPage()
{
    // Clear error message
    loginErrorLabel->setVisible(false);

    // Clear fields for fresh start
    loginEmailField->clear();
    loginPasswordField->clear();

    // Switch to sign-in page (index 1)
    stackedWidget->setCurrentIndex(1);

    // Animate the new page
    startEntranceAnimation(signInCard);
}

// ============================================================================
// SIGN IN PAGE HANDLERS
// ============================================================================
void LoginDialog::handleSignIn()
{
    signInErrorLabel->setVisible(false);

    QString errorMsg;
    if (!validateSignInForm(errorMsg))
    {
        signInErrorLabel->setText(errorMsg);
        signInErrorLabel->setVisible(true);
        shakeWidget(signInCard);
        return;
    }

    const QString name = signInNameField->text().trimmed();
    const QString email = signInEmailField->text().trimmed();
    const QString password = signInPasswordField->text();

    // Register new user in database
    if (!db.registerUser(email, password, email, name))
    {
        signInErrorLabel->setText("Email already exists or account creation failed.");
        signInErrorLabel->setVisible(true);
        shakeWidget(signInCard);
        return;
    }

    // Clear the fields for fresh start
    signInNameField->clear();
    signInEmailField->clear();
    signInPasswordField->clear();
    signInConfirmPasswordField->clear();

    // Switch back to login page so user can log in
    switchToLoginPage();
}

bool LoginDialog::validateSignInForm(QString &errorMsg)
{
    const QString name = signInNameField->text().trimmed();
    const QString email = signInEmailField->text().trimmed();
    const QString password = signInPasswordField->text();
    const QString confirmPassword = signInConfirmPasswordField->text();

    if (name.isEmpty())
    {
        errorMsg = "Please enter your full name.";
        return false;
    }

    if (email.isEmpty())
    {
        errorMsg = "Please enter your email.";
        return false;
    }

    // Strictly require a @gmail.com address
    if (!email.endsWith("@gmail.com", Qt::CaseInsensitive))
    {
        errorMsg = "Only @gmail.com addresses are accepted.";
        return false;
    }

    if (password.isEmpty())
    {
        errorMsg = "Please enter a password.";
        return false;
    }

    if (password.length() < 6)
    {
        errorMsg = "Password must be at least 6 characters long.";
        return false;
    }

    if (password != confirmPassword)
    {
        errorMsg = "Passwords do not match.";
        return false;
    }

    return true;
}

void LoginDialog::switchToLoginPage()
{
    // Clear error message
    signInErrorLabel->setVisible(false);

    // Clear fields for fresh start
    signInNameField->clear();
    signInEmailField->clear();
    signInPasswordField->clear();
    signInConfirmPasswordField->clear();

    // Switch to login page (index 0)
    stackedWidget->setCurrentIndex(0);

    // Animate the new page
    startEntranceAnimation(loginCard);
}

// ============================================================================
// ENTER KEY NAVIGATION - LOGIN PAGE
// ============================================================================
void LoginDialog::onLoginEmailReturnPressed()
{
    // Move focus from Email field to Password field
    loginPasswordField->setFocus();
}

// ============================================================================
// ENTER KEY NAVIGATION - SIGN IN PAGE
// ============================================================================
void LoginDialog::onSignInNameReturnPressed()
{
    // Move focus from Name field to Email field
    signInEmailField->setFocus();
}

void LoginDialog::onSignInEmailReturnPressed()
{
    // Move focus from Email field to Password field
    signInPasswordField->setFocus();
}

void LoginDialog::onSignInPasswordReturnPressed()
{
    // Move focus from Password field to Confirm Password field
    signInConfirmPasswordField->setFocus();
}

// ============================================================================
// UTILITY METHODS
// ============================================================================

// Horizontal shake animation triggered on validation / credential failure
void LoginDialog::shakeWidget(QWidget *widget)
{
    // Record the original geometry so we always return to it
    const QRect original = widget->geometry();
    const int amplitude = 10; // pixels left/right
    const int stepMs = 40;    // duration of each half-swing

    // Build key-frames: right → left → right → left → centre
    struct Frame
    {
        int delayMs;
        int offsetX;
    };
    const Frame frames[] = {
        {0 * stepMs, amplitude},
        {1 * stepMs, -amplitude},
        {2 * stepMs, amplitude},
        {3 * stepMs, -amplitude},
        {4 * stepMs, 0}};

    for (const auto &f : frames)
    {
        QTimer::singleShot(f.delayMs, widget, [widget, original, f]()
                           {
            QRect shifted = original;
            shifted.translate(f.offsetX, 0);

            auto *anim = new QPropertyAnimation(widget, "geometry", widget);
            anim->setDuration(35);
            anim->setStartValue(widget->geometry());
            anim->setEndValue(shifted);
            anim->setEasingCurve(QEasingCurve::OutQuad);
            anim->start(QAbstractAnimation::DeleteWhenStopped); });
    }
}
void LoginDialog::loadTheme()
{
    QFile file(":/style.qss");
    if (!file.open(QFile::ReadOnly))
        return;
    setStyleSheet(styleSheet() + "\n" + QString::fromUtf8(file.readAll()));
    file.close();
}

void LoginDialog::startEntranceAnimation(QWidget *card)
{
    auto *opacity = new QGraphicsOpacityEffect(card);
    opacity->setOpacity(0.0);
    card->setGraphicsEffect(opacity);

    auto *fadeAnim = new QPropertyAnimation(opacity, "opacity", card);
    fadeAnim->setDuration(650);
    fadeAnim->setStartValue(0.0);
    fadeAnim->setEndValue(1.0);
    fadeAnim->setEasingCurve(QEasingCurve::OutCubic);

    const QRect endRect = card->geometry();
    const QRect startRect = QRect(endRect.x(), endRect.y() + 26, endRect.width(), endRect.height());

    auto *moveAnim = new QPropertyAnimation(card, "geometry", card);
    moveAnim->setDuration(650);
    moveAnim->setStartValue(startRect);
    moveAnim->setEndValue(endRect);
    moveAnim->setEasingCurve(QEasingCurve::OutCubic);

    fadeAnim->start(QAbstractAnimation::DeleteWhenStopped);
    moveAnim->start(QAbstractAnimation::DeleteWhenStopped);
}
