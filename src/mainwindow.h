#pragma once

#include <QMainWindow>
#include <QString>

class SidebarWidget;
class DashboardWidget;
class ChatWidget;
class NotesWidget;
class QStackedWidget;
class QParallelAnimationGroup;
class DatabaseManager;

// ─────────────────────────────────────────────────────────────────────────────
//  MainWindow  —  Shell layout
//
//  Layout:
//  ┌──────────────┬────────────────────────────────────┐
//  │  SidebarWidget (240px fixed)  │  QStackedWidget   │
//  │                               │  ┌─────────────┐  │
//  │  • Nav items                  │  │ Dashboard   │  │
//  │  • Sessions list              │  │ Chat        │  │
//  │  • User avatar                │  │ Summary     │  │
//  │                               │  │ Flashcards  │  │
//  │                               │  │ Quiz        │  │
//  │                               │  │ Notes       │  │
//  │                               │  └─────────────┘  │
//  └───────────────────────────────┴───────────────────┘
// ─────────────────────────────────────────────────────────────────────────────
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);

    // Called by AuthWindow once the user is authenticated
    void setUser(const QString &username);

private slots:
    void onNavRequested(const QString &page);
    void onDashboardAction(const QString &action);
    void onNewSession();
    void toggleSidebar();
    void onDeleteSession(const QString &sessionId);
    void onRenameSession(const QString &sessionId, const QString &currentTitle);

private:
    SidebarWidget   *m_sidebar   = nullptr;
    DashboardWidget *m_dashboard = nullptr;
    ChatWidget      *m_chat      = nullptr;
    NotesWidget     *m_notes     = nullptr;
    QStackedWidget  *m_stack     = nullptr;
    QParallelAnimationGroup *m_sidebarGroup = nullptr;
    DatabaseManager *m_db        = nullptr;

    QString m_username;

    void navigateTo(const QString &page);
    void refreshSidebarSessions();
};
