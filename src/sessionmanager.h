#pragma once

#include <QObject>
#include <QString>
#include <QVector>

#include "databasemanager.h"

// ─────────────────────────────────────────────────────────────────────────────
//  SessionManager
//  Creates, deletes and switches between named chat sessions.
//  Each session maps to a conversation_id stored in SQLite.
// ─────────────────────────────────────────────────────────────────────────────
class SessionManager : public QObject
{
    Q_OBJECT

public:
    explicit SessionManager(DatabaseManager *db, QObject *parent = nullptr);

    // Create a new session, returns its id
    QString createSession(const QString &username);

    // Load all sessions for a user
    QVector<Session> sessionsForUser(const QString &username);

    // Delete a session and all its messages
    void deleteSession(const QString &sessionId, const QString &username);

    // Rename a session title
    void renameSession(const QString &sessionId, const QString &title);

    QString activeSessionId() const { return m_activeId; }
    void setActiveSession(const QString &id) { m_activeId = id; }

signals:
    void sessionCreated(const Session &session);
    void sessionDeleted(const QString &sessionId);

private:
    DatabaseManager *m_db = nullptr;
    QString          m_activeId;
};
