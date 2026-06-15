#pragma once

#include <QObject>
#include <QSqlDatabase>
#include <QString>
#include <QVector>

struct Session {
    QString id;       // UUID
    QString title;    // first message truncated
    QString created;  // ISO date
};

struct Note {
    int id;
    QString content;
    QString created;
};

class DatabaseManager : public QObject
{
    Q_OBJECT

public:
    explicit DatabaseManager(QObject *parent = nullptr);

    bool init();

    // ── Auth ──────────────────────────────────────────────────────────────────
    bool checkCredentials(const QString &username, const QString &password);
    bool registerUser(const QString &username, const QString &password,
                      const QString &email, const QString &fullName);

    // ── Sessions ──────────────────────────────────────────────────────────────
    bool             createSession(const QString &username, const QString &sessionId,
                        const QString &title,   const QString &created);
    QVector<Session> sessionsForUser(const QString &username);
    void             deleteSession(const QString &username, const QString &sessionId);
    void             renameSession(const QString &sessionId, const QString &title);

    // ── Notes ─────────────────────────────────────────────────────────────────
    bool          insertNote(const QString &username, const QString &content);
    QVector<Note> notesForUser(const QString &username);
    void          deleteNote(int noteId);
    void          clearNotes(const QString &username);

    // ── Chat messages ─────────────────────────────────────────────────────────
    struct ChatMessageRow {
        QString role;
        QString content;
    };

    bool insertChatMessage(const QString &username, const QString &role,
                           const QString &content,
                           const QString &sessionId = QString());

    QVector<ChatMessageRow> chatMessagesForUser(const QString &username,
                                                const QString &sessionId = QString(),
                                                int maxRows = 500);

    QVector<ChatMessageRow> searchMessages(const QString &username,
                                           const QString &keyword,
                                           const QString &sessionId = QString());

private:
    QSqlDatabase db;

    QString databasePath() const;
    bool    ensureSchema();
    bool    ensureDefaultUser();

    static QString randomSaltHex(int bytes = 16);
    static QString hashPasswordHex(const QString &password, const QString &saltHex);
};
