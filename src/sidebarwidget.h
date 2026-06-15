#pragma once

#include <QWidget>
#include <QString>
#include <QVector>

class QLabel;
class QPushButton;
class QVBoxLayout;

// ─────────────────────────────────────────────────────────────────────────────
//  SidebarWidget
//  Fixed left-column navigation panel.
//
//  Emits:
//    navRequested(page)  – user clicked a nav item ("chat", "summary",
//                          "flashcards", "quiz", "notes")
//    newSessionRequested – user clicked "+ New chat"
//    sessionSelected(id) – user clicked a session history item
// ─────────────────────────────────────────────────────────────────────────────
class SidebarWidget : public QWidget
{
    Q_OBJECT

public:
    explicit SidebarWidget(QWidget *parent = nullptr);

    void setUser(const QString &username);
    void setActivePage(const QString &page);   // "chat","summary","flashcards","quiz","notes"
    void addSession(const QString &title, const QString &sessionId);
    void clearSessions();

signals:
    void navRequested(const QString &page);
    void newSessionRequested();
    void sessionSelected(const QString &sessionId);
    void sessionDeleteRequested(const QString &sessionId);
    void sessionRenameRequested(const QString &sessionId, const QString &currentTitle);

private:
    QLabel      *m_avatarLabel    = nullptr;
    QLabel      *m_usernameLabel  = nullptr;
    QLabel      *m_userSubLabel   = nullptr;

    QVBoxLayout *m_sessionList    = nullptr;  // dynamic session buttons
    QWidget     *m_sessionArea    = nullptr;

    QVector<QPushButton *> m_navButtons;
    QString m_activePage;

    QPushButton *makeNavButton(const QString &icon,
                               const QString &label,
                               const QString &page);
    void updateNavStyles();
    QString initials(const QString &username) const;
};
