#include "loginwidget.h"

#include <QPixmap>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QFormLayout>
#include <QLineEdit>
#include <QPushButton>
#include <QLabel>
#include <QEasingCurve>

LoginWidget::LoginWidget(QWidget *parent) : QWidget(parent) {
    setupUI();
    applyStyles();
}

void LoginWidget::setupUI() {
    // Main horizontal layout
    auto *mainLayout = new QHBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(0);

    // Add stretch at very beginning to push content down
    mainLayout->addStretch(1);

    // Left Panel - Illustration with animated robot
    leftPanel = new QWidget(this);
    leftPanel->setStyleSheet(R"(
        QWidget {
            background: qlineargradient(x1:0, y1:0, x2:1, y2:1,
                stop:0 #0b1020, stop:0.55 #14103a, stop:1 #0a0e18);
        }
    )");
    
    auto *leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setAlignment(Qt::AlignCenter);
    leftLayout->setContentsMargins(40, 40, 40, 40);
    leftLayout->setSpacing(20);

    // Add stretch at top for vertical centering
    leftLayout->addStretch();

    illustrationLabel = new QLabel(leftPanel);
    illustrationLabel->setMinimumSize(300, 400);
    illustrationLabel->setMaximumSize(300, 400);
    illustrationLabel->setAlignment(Qt::AlignCenter);
    illustrationLabel->setAttribute(Qt::WA_TranslucentBackground, true);
    illustrationLabel->setScaledContents(true);

    QPixmap illustration(":/robot_ai-removebg-preview.png");
    if (!illustration.isNull()) {
        illustrationLabel->setPixmap(illustration.scaled(300, 400, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    }

    // Title below robot
    titleLabel = new QLabel("Turn your ideas into reality", leftPanel);
    titleLabel->setAlignment(Qt::AlignCenter);
    titleLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold;");

    leftLayout->addWidget(illustrationLabel);
    leftLayout->addWidget(titleLabel);
    
    // Add stretch at bottom for vertical centering
    leftLayout->addStretch();

    // Right Panel - Form with white background
    rightPanel = new QWidget(this);
    rightPanel->setStyleSheet("background: white;");
    
    auto *rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setAlignment(Qt::AlignCenter);
    rightLayout->setContentsMargins(80, 0, 80, 0);
    rightLayout->setSpacing(20);

    // Add stretch at very beginning to push content down
    rightLayout->addStretch(1);

    // Title and subtitle - perfectly centered
    subtitleLabel = new QLabel("Welcome Back", rightPanel);
    subtitleLabel->setStyleSheet("color: #6366f1; font-size: 32px; font-weight: bold;");
    subtitleLabel->setAlignment(Qt::AlignCenter);
    rightLayout->addWidget(subtitleLabel);

    formSubtitle = new QLabel("Sign in to continue to SmartPDFChat", rightPanel);
    formSubtitle->setStyleSheet("color: #6c757d; font-size: 18px;");
    formSubtitle->setAlignment(Qt::AlignCenter);
    rightLayout->addWidget(formSubtitle);

    // Add spacing after subtitle
    rightLayout->addSpacing(40);

    // Form layout with proper margins for centered column
    auto *formLayout = new QFormLayout();
    formLayout->setSpacing(20);
    formLayout->setContentsMargins(0, 30, 0, 0);

    // Name field (for signup mode) - hidden by default
    nameField = new QLineEdit(rightPanel);
    nameField->setPlaceholderText("Enter your name");
    nameField->setStyleSheet(R"(
        QLineEdit {
            border: 2px solid #e9ecef;
            border-radius: 12px;
            padding: 16px 20px 16px 50px;
            font-size: 14px;
            background: #f8f9fa url(:/user-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            color: #495057;
            font-weight: 500;
        }
        QLineEdit:focus {
            border-color: #6366f1;
            background: white url(:/user-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            outline: none;
        }
    )");
    nameField->hide(); // Hidden in login mode
    nameField->setMinimumHeight(50);

    // Email field (for signup mode) - hidden by default
    emailEdit = new QLineEdit(rightPanel);
    emailEdit->setPlaceholderText("Enter your email");
    emailEdit->setStyleSheet(R"(
        QLineEdit {
            border: 2px solid #e9ecef;
            border-radius: 12px;
            padding: 16px 20px 16px 50px;
            font-size: 14px;
            background: #f8f9fa url(:/mail-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            color: #495057;
            font-weight: 500;
        }
        QLineEdit:focus {
            border-color: #6366f1;
            background: white url(:/mail-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            outline: none;
        }
    )");
    emailEdit->hide(); // Hidden in login mode
    emailEdit->setMinimumHeight(50);

    usernameEdit = new QLineEdit(rightPanel);
    usernameEdit->setPlaceholderText("Username");
    usernameEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    usernameEdit->setStyleSheet(R"(
        QLineEdit {
            border: 2px solid #e9ecef;
            border-radius: 12px;
            padding: 16px 20px 16px 50px;
            font-size: 14px;
            background: #f8f9fa url(:/user-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            color: #495057;
            font-weight: 500;
        }
        QLineEdit:focus {
            border-color: #6366f1;
            background: white url(:/user-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            outline: none;
        }
    )");
    usernameEdit->setMinimumHeight(50);

    passwordEdit = new QLineEdit(rightPanel);
    passwordEdit->setPlaceholderText("Create a password");
    passwordEdit->setEchoMode(QLineEdit::Password);
    passwordEdit->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    passwordEdit->setStyleSheet(R"(
        QLineEdit {
            border: 2px solid #e9ecef;
            border-radius: 12px;
            padding: 16px 20px 16px 50px;
            font-size: 14px;
            background: #f8f9fa url(:/lock-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            color: #495057;
            font-weight: 500;
        }
        QLineEdit:focus {
            border-color: #6366f1;
            background: white url(:/lock-icon.png) no-repeat;
            background-position: 16px center;
            background-origin: content;
            outline: none;
        }
    )");
    passwordEdit->setMinimumHeight(50);

    // Add fields to form layout (will be dynamically managed in toggleMode)
    formLayout->addRow("", nameField);
    formLayout->addRow("", emailEdit);
    formLayout->addRow("", usernameEdit);
    formLayout->addRow("", passwordEdit);

    // Add spacing after form
    rightLayout->addSpacing(20);

    // Add form layout directly to rightLayout
    rightLayout->addLayout(formLayout);

    // Buttons container for proper centering
    auto *buttonContainer = new QWidget(rightPanel);
    auto *buttonContainerLayout = new QVBoxLayout(buttonContainer);
    buttonContainerLayout->setContentsMargins(0, 0, 0, 0);
    buttonContainerLayout->setSpacing(10);

    loginButton = new QPushButton("Sign In", rightPanel);
    loginButton->setStyleSheet(R"(
        QPushButton {
            background: #6366f1;
            color: white;
            border: none;
            border-radius: 12px;
            padding: 16px 32px;
            font-size: 16px;
            font-weight: 600;
        }
        QPushButton:hover {
            background: #5558dd;
        }
        QPushButton:pressed {
            background: #4c5fd9;
        }
    )");
    loginButton->setMinimumHeight(50);
    buttonContainerLayout->addWidget(loginButton);

    backButton = new QPushButton("Back to Welcome", rightPanel);
    backButton->setStyleSheet(R"(
        QPushButton {
            background: transparent;
            color: #6c757d;
            border: 1px solid #dee2e6;
            border-radius: 12px;
            padding: 16px 32px;
            font-size: 14px;
        }
        QPushButton:hover {
            background: #f8f9fa;
            border-color: #6366f1;
            color: #6366f1;
        }
    )");
    backButton->setMinimumHeight(45);
    buttonContainerLayout->addWidget(backButton);

    rightLayout->addWidget(buttonContainer);

    // Add spacing after buttons
    rightLayout->addSpacing(20);

    // Add bottom link at very bottom - centered
    bottomLink = new QLabel("Not registered yet? <a href='#' style='color: #6366f1; text-decoration: none;'>Create an account</a>", rightPanel);
    bottomLink->setAlignment(Qt::AlignCenter);
    bottomLink->setStyleSheet("color: #6c757d; font-size: 14px;");
    bottomLink->setOpenExternalLinks(false);
    rightLayout->addWidget(bottomLink);

    // Add stretch at very end to complete vertical centering
    rightLayout->addStretch(1);

    // Add panels to main layout
    mainLayout->addWidget(leftPanel, 1); // 1:1 ratio
    mainLayout->addWidget(rightPanel, 1);

    // Add stretch at very end to complete vertical centering
    mainLayout->addStretch(1);

    // Connect signals
    connect(loginButton, &QPushButton::clicked, [this]() {
        if (!usernameEdit->text().isEmpty() && !passwordEdit->text().isEmpty()) {
            const QString username = usernameEdit->text();
            emit loginSucceeded(username);
        }
    });
    
    connect(backButton, &QPushButton::clicked, [this]() {
        // Signal to go back to welcome screen
        static const QString empty;
        emit loginSucceeded(empty); // Empty string indicates back action
    });

    // Connect bottom link to toggle mode
    connect(bottomLink, &QLabel::linkActivated, [this]() {
        // Check current mode and toggle
        bool isCurrentlySignup = nameField->isVisible();
        toggleMode(!isCurrentlySignup);
    });

    // Start floating animation
    startFloatingAnimation();
}

void LoginWidget::applyStyles() {
    // Additional styling if needed
}

void LoginWidget::toggleMode(bool isSignup) {
    if (isSignup) {
        // Signup Mode
        subtitleLabel->setText("Sign Up");
        formSubtitle->setText("Create your account to get started");
        loginButton->setText("Sign Up");
        bottomLink->setText("Already have an account? <a href='#' style='color: #6366f1; text-decoration: none;'>Log In</a>");
        
        // Show signup fields
        nameField->show();
        emailEdit->show();
        
        // Update placeholders for signup
        usernameEdit->setPlaceholderText("Username");
        
        // Update button styling with Dark Purple/Navy gradient
        loginButton->setStyleSheet(R"(
            QPushButton {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 #1a103c, stop:0.5 #14103a, stop:1 #0a0e18);
                color: white;
                border: none;
                border-radius: 12px;
                padding: 16px 32px;
                font-size: 16px;
                font-weight: 600;
            }
            QPushButton:hover {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 #2a1c4c, stop:0.5 #24205a, stop:1 #1a1e28);
            }
            QPushButton:pressed {
                background: qlineargradient(x1:0, y1:0, x2:1, y2:0,
                    stop:0 #0a0e18, stop:0.5 #14103a, stop:1 #1a103c);
            }
        )");
    } else {
        // Login Mode
        subtitleLabel->setText("Welcome Back");
        formSubtitle->setText("Sign in to continue to SmartPDFChat");
        loginButton->setText("Sign In");
        bottomLink->setText("Not registered yet? <a href='#' style='color: #6366f1; text-decoration: none;'>Create an account</a>");
        
        // Hide signup fields
        nameField->hide();
        emailEdit->hide();
        
        // Update placeholders for login
        usernameEdit->setPlaceholderText("Username");
        
        // Update button styling with solid purple
        loginButton->setStyleSheet(R"(
            QPushButton {
                background: #6366f1;
                color: white;
                border: none;
                border-radius: 12px;
                padding: 16px 32px;
                font-size: 16px;
                font-weight: 600;
            }
            QPushButton:hover {
                background: #5558dd;
            }
            QPushButton:pressed {
                background: #4c5fd9;
            }
        )");
    }
}

void LoginWidget::startFloatingAnimation() {
    if (!illustrationLabel)
        return;

    floatingAnimation = new QPropertyAnimation(illustrationLabel, "geometry", this);
    floatingAnimation->setDuration(2000);
    floatingAnimation->setLoopCount(-1); // Loop forever
    floatingAnimation->setEasingCurve(QEasingCurve::InOutSine);

    QRect currentRect = illustrationLabel->geometry();
    floatingAnimation->setKeyValueAt(0.0, currentRect);
    floatingAnimation->setKeyValueAt(0.25, currentRect.adjusted(0, -20, 0, -20));
    floatingAnimation->setKeyValueAt(0.5, currentRect);
    floatingAnimation->setKeyValueAt(0.75, currentRect.adjusted(0, 20, 0, 20));
    floatingAnimation->setKeyValueAt(1.0, currentRect);

    floatingAnimation->start(QAbstractAnimation::DeleteWhenStopped);
}
