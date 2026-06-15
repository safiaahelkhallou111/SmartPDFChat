#ifndef WELCOMEWIDGET_H
#define WELCOMEWIDGET_H

#include <QWidget>
#include <QLabel>
#include <QPushButton>
#include <QPropertyAnimation>
#include <QTimer>
#include <QGraphicsOpacityEffect>
#include <QVBoxLayout>
#include <QEasingCurve>

class WelcomeWidget : public QWidget {
    Q_OBJECT
public:
    explicit WelcomeWidget(QWidget *parent = nullptr);

signals:
    void getStartedClicked();

protected:
    void showEvent(QShowEvent *event) override;
    void resizeEvent(QResizeEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void startIntro();
    void startTyping();
    void updateTypingFrame();
    void startButtonFadeIn();
    void startFloatingAnimation();

    QLabel *robotImageLabel = nullptr;
    QLabel *welcomeLabel = nullptr;
    QLabel *messageLabel = nullptr;
    QPushButton *getStartedButton = nullptr;

    QTimer typingTimer;
    QString fullMessage;
    int typedChars = 0;

    bool introStarted = false;
    QPropertyAnimation *floatingAnimation = nullptr;
    QPropertyAnimation *hoverAnimation = nullptr;
    bool isHovered = false;
};

#endif
