#pragma once

#include "apiclient.h"
#include "databasemanager.h"
#include "pdfattachmentbar.h"
#include "sessionmanager.h"

#include <QWidget>
#include <QString>
#include <QTimer>

class QLabel;
class QFrame;
class QLineEdit;
class QPlainTextEdit;
class QPushButton;
class QTextBrowser;
class QVBoxLayout;

class ChatWidget : public QWidget
{
    Q_OBJECT

public:
    explicit ChatWidget(QWidget *parent = nullptr);

    void setUsername(const QString &uname);
    void loadSession(const QString &sessionId);
    void newSession();
    QString activeSessionId() const { return m_activeSessionId; }

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private slots:
    void sendMessage();
    void attachPdf();

    // ApiClient
    void onToken(const QString &token);
    void onResponseFinished(const QString &fullText);
    void onApiError(const QString &message);
    void onPdfUploadStarted(const QString &fileName);
    void onPdfUploadProgress(int percent);
    void onPdfUploaded(const QString &docId, const QString &fileName);
    void onPdfUploadFailed(const QString &message);
    void onAttachmentRemoved();

    // Typing indicator timer
    void onTypingTick();
    void onAnchorClicked(const QUrl &link);

signals:
    void noteAdded();
    void sessionsChanged();
    void backToDashboardRequested();

private:
    // ── Layout ────────────────────────────────────────────────────────────────
    QVBoxLayout *m_rootLayout          = nullptr;

    // ── Welcome (empty) state ─────────────────────────────────────────────────
    QWidget     *m_welcomeContainer    = nullptr;
    QLabel      *m_greetingLabel       = nullptr;

    // ── Active (chat) state ────────────────────────────────────────────────────
    QFrame      *m_historyFrame        = nullptr;
    QFrame      *m_composerFrame       = nullptr;

    // ── UI ────────────────────────────────────────────────────────────────────
    QTextBrowser     *m_historyBrowser = nullptr;
    QWidget          *m_typingWidget   = nullptr;
    QLabel           *m_typingLabel    = nullptr;
    QPlainTextEdit   *m_composer       = nullptr;
    QPushButton      *m_sendButton     = nullptr;
    QPushButton      *m_attachButton   = nullptr;
    PdfAttachmentBar *m_attachmentBar  = nullptr;

    // ── Services ──────────────────────────────────────────────────────────────
    ApiClient       m_api;
    DatabaseManager m_db;
    SessionManager *m_sessionMgr = nullptr;
    QString         m_username;
    QString         m_activeSessionId;

    // ── Streaming ─────────────────────────────────────────────────────────────
    QString m_currentResponseBuffer;
    int     m_assistantAnchor = -1;

    // ── Typing indicator ──────────────────────────────────────────────────────
    QTimer *m_typingTimer  = nullptr;
    int     m_typingDots   = 0;

    // ── Helpers ───────────────────────────────────────────────────────────────
    void    updateLayoutState(bool isEmpty);
    QString htmlEscape(const QString &text) const;
    QString renderMarkdown(const QString &text) const;
    void    scrollToBottom();
    QString bubbleHtml(const QString &role,
                       const QString &pill,
                       const QString &bodyHtml) const;
    void    appendMessage(const QString &role,
                       const QString &displayName,
                       const QString &plainBody);
    void    persistAndShow(const QString &role,
                        const QString &displayName,
                        const QString &plainBody);
    void    loadHistoryFromDb();
    void    updateLiveAssistantBubble();
    void    setUiBusy(bool busy);
    void    showTypingIndicator(bool show);
};
