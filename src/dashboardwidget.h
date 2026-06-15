#pragma once

#include <QWidget>
#include <QString>

class QLabel;
class QPropertyAnimation;

// ─────────────────────────────────────────────────────────────────────────────
//  DashboardWidget
//  Welcome / home screen shown when the app launches or no session is active.
//
//  Shows:
//   • Greeting header with username
//   • Quick action cards (New chat, Upload PDF, Flashcards, Quiz)
//   • Stats row (messages today, PDFs indexed, streak)
//   • Recent documents list
//
//  Emits:
//    actionRequested(action)  — "new_chat", "upload_pdf",
//                               "flashcards", "quiz", "notes", "summary"
// ─────────────────────────────────────────────────────────────────────────────
class DashboardWidget : public QWidget
{
    Q_OBJECT

public:
    explicit DashboardWidget(QWidget *parent = nullptr);

    void setUser(const QString &username);
    void setStats(int messagesTotal, int pdfsIndexed, int sessionCount);
    void addRecentDocument(const QString &name, const QString &date);
    void clearRecentDocuments();

signals:
    void actionRequested(const QString &action);

protected:
    void showEvent(QShowEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QLabel *m_greetingLabel = nullptr;
    QLabel *m_subLabel      = nullptr;
    QLabel *m_statMessages  = nullptr;
    QLabel *m_statPdfs      = nullptr;
    QLabel *m_statSessions  = nullptr;

    QWidget *m_recentContainer = nullptr;

    QLabel  *m_robotLabel = nullptr;
    QPropertyAnimation *m_robotAnim = nullptr;
    QPropertyAnimation *m_hoverAnim = nullptr;
    bool m_isHovered = false;

    QWidget *makeActionCard(const QString &icon,
                            const QString &title,
                            const QString &desc,
                            const QString &action);
    QWidget *makeStatCard(QLabel **valueOut,
                          const QString &label);
    void     addRecentItem(const QString &name, const QString &date);
};
