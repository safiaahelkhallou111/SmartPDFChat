#include "welcomewidget.h"

#include <QPixmap>
#include <QPainter>
#include <QShowEvent>
#include <QResizeEvent>
#include <QVBoxLayout>
#include <QEasingCurve>
#include <QDebug>
#include <QSvgRenderer>
WelcomeWidget::WelcomeWidget(QWidget *parent) : QWidget(parent) {
    setAttribute(Qt::WA_StyledBackground, true);
    setStyleSheet(R"(
        WelcomeWidget {
            background: qradialgradient(cx:0.5, cy:0.42, radius:0.55, fx:0.5, fy:0.42,
                stop:0 #4c1d95, stop:0.45 #0e1524, stop:1 #0c0f14);
        }
    )");

    // Main layout
    auto *mainLayout = new QVBoxLayout(this);
    mainLayout->setContentsMargins(0, 0, 0, 0);
    mainLayout->setSpacing(20);

    // Vertical centering
    mainLayout->addStretch(1);

    // Robot container (to prevent geometry jumping in layout animations)
    auto *robotContainer = new QWidget(this);
    robotContainer->setFixedSize(400, 520);

    robotImageLabel = new QLabel(robotContainer);
    robotImageLabel->setObjectName("robotLabel");
    robotImageLabel->setGeometry(0, 20, 400, 480);
    robotImageLabel->setAlignment(Qt::AlignCenter);
    robotImageLabel->setAttribute(Qt::WA_TranslucentBackground, true);
    robotImageLabel->setScaledContents(true);

    QPixmap robotPx(QStringLiteral(":/assets/chatbot.png"));
    if (!robotPx.isNull()) {
        robotPx = robotPx.scaled(400, 480, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    robotImageLabel->setPixmap(robotPx);
    robotImageLabel->installEventFilter(this);

    // Title label
    welcomeLabel = new QLabel("Welcome to SmartPDFChat", this);
    welcomeLabel->setAlignment(Qt::AlignCenter);
    welcomeLabel->setStyleSheet("color: white; font-size: 24px; font-weight: bold;");

    // Subtitle label
    messageLabel = new QLabel(this);
    messageLabel->setAlignment(Qt::AlignCenter);
    messageLabel->setStyleSheet("color: rgba(255,255,255,0.65); font-size: 14px; line-height: 1.4;");

    // Get Started button
    getStartedButton = new QPushButton("Get Started", this);
    getStartedButton->setCursor(Qt::PointingHandCursor);
    getStartedButton->setObjectName("primaryButton");
    getStartedButton->setMinimumHeight(44);
    getStartedButton->setMinimumWidth(240);
    getStartedButton->setMaximumWidth(400);
    getStartedButton->setEnabled(false);

    auto *btnOpacity = new QGraphicsOpacityEffect(getStartedButton);
    btnOpacity->setOpacity(0.0);
    getStartedButton->setGraphicsEffect(btnOpacity);

    // Add widgets to layout
    mainLayout->addWidget(robotContainer, 0, Qt::AlignCenter);
    mainLayout->addWidget(welcomeLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(messageLabel, 0, Qt::AlignCenter);
    mainLayout->addWidget(getStartedButton, 0, Qt::AlignCenter);

    // Vertical centering
    mainLayout->addStretch(1);

    fullMessage = "Initializing your Private AI assistant...";
    typingTimer.setInterval(22);
    connect(&typingTimer, &QTimer::timeout, this, &WelcomeWidget::updateTypingFrame);
    connect(getStartedButton, &QPushButton::clicked, this, &WelcomeWidget::getStartedClicked);
}

void WelcomeWidget::showEvent(QShowEvent *event) {
    QWidget::showEvent(event);
    if (introStarted)
        return;
    introStarted = true;
    QTimer::singleShot(0, this, &WelcomeWidget::startIntro);
}

void WelcomeWidget::resizeEvent(QResizeEvent *event) {
    QWidget::resizeEvent(event);
}

void WelcomeWidget::startIntro() {
    startTyping();
    startFloatingAnimation();
}

void WelcomeWidget::startTyping() {
    typedChars = 0;
    messageLabel->setText(QString());
    typingTimer.start();
}

void WelcomeWidget::updateTypingFrame() {
    if (typedChars >= fullMessage.size()) {
        typingTimer.stop();
        startButtonFadeIn();
        return;
    }

    typedChars = qMin(fullMessage.size(), typedChars + 2);
    messageLabel->setText(fullMessage.left(typedChars));
}

void WelcomeWidget::startButtonFadeIn() {
    auto *effect = qobject_cast<QGraphicsOpacityEffect *>(getStartedButton->graphicsEffect());
    if (!effect)
        return;

    getStartedButton->setEnabled(true);

    auto *fade = new QPropertyAnimation(effect, "opacity", this);
    fade->setDuration(650);
    fade->setStartValue(0.0);
    fade->setEndValue(1.0);
    fade->setEasingCurve(QEasingCurve::OutCubic);
    fade->start(QAbstractAnimation::DeleteWhenStopped);
}

void WelcomeWidget::startFloatingAnimation() {
    if (!robotImageLabel)
        return;

    floatingAnimation = new QPropertyAnimation(robotImageLabel, "pos", this);
    floatingAnimation->setDuration(3000);
    floatingAnimation->setLoopCount(-1);
    floatingAnimation->setEasingCurve(QEasingCurve::InOutSine);

    floatingAnimation->setKeyValueAt(0.0, QPoint(0, 20));
    floatingAnimation->setKeyValueAt(0.5, QPoint(0, 0));
    floatingAnimation->setKeyValueAt(1.0, QPoint(0, 20));

    floatingAnimation->start();
}

bool WelcomeWidget::eventFilter(QObject *watched, QEvent *event) {
    if (watched == robotImageLabel) {
        if (event->type() == QEvent::Enter) {
            isHovered = true;
            if (floatingAnimation) {
                floatingAnimation->stop();
            }
            if (hoverAnimation) {
                hoverAnimation->stop();
                delete hoverAnimation;
            }
            hoverAnimation = new QPropertyAnimation(robotImageLabel, "pos", this);
            hoverAnimation->setDuration(400);
            hoverAnimation->setEasingCurve(QEasingCurve::OutBack);
            hoverAnimation->setStartValue(robotImageLabel->pos());
            hoverAnimation->setEndValue(QPoint(0, -10)); // Playful jump up
            hoverAnimation->start();
        }
        else if (event->type() == QEvent::Leave) {
            isHovered = false;
            if (hoverAnimation) {
                hoverAnimation->stop();
                delete hoverAnimation;
            }
            hoverAnimation = new QPropertyAnimation(robotImageLabel, "pos", this);
            hoverAnimation->setDuration(300);
            hoverAnimation->setEasingCurve(QEasingCurve::OutQuad);
            hoverAnimation->setStartValue(robotImageLabel->pos());
            hoverAnimation->setEndValue(QPoint(0, 20));
            connect(hoverAnimation, &QPropertyAnimation::finished, this, [this]() {
                if (!isHovered && floatingAnimation) {
                    floatingAnimation->start();
                }
            });
            hoverAnimation->start();
        }
    }
    return QWidget::eventFilter(watched, event);
}
