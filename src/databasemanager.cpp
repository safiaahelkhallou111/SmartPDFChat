#include "databasemanager.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDebug>
#include <QRandomGenerator>
#include <QSqlError>
#include <QSqlQuery>

DatabaseManager::DatabaseManager(QObject *parent) : QObject(parent) {}

// ─────────────────────────────────────────────────────────────────────────────
//  Init
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::init()
{
    if (db.isValid() && db.isOpen())
        return true;

    const QString connectionName = QStringLiteral("smartpdfchat_auth");
    if (QSqlDatabase::contains(connectionName))
        db = QSqlDatabase::database(connectionName);
    else
        db = QSqlDatabase::addDatabase(QStringLiteral("QSQLITE"), connectionName);

    db.setDatabaseName(databasePath());

    if (!db.open()) {
        qDebug() << "DB Open Error:" << db.lastError().text();
        return false;
    }

    if (!ensureSchema()) {
        qDebug() << "Schema error:" << db.lastError().text();
        return false;
    }

    ensureDefaultUser();
    return true;
}

QString DatabaseManager::databasePath() const
{
    return QCoreApplication::applicationDirPath() + QStringLiteral("/smartpdfchat.db");
}

// ─────────────────────────────────────────────────────────────────────────────
//  Schema
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::ensureSchema()
{
    QSqlQuery q(db);

    // Users
    if (!q.exec(R"(
        CREATE TABLE IF NOT EXISTS users (
            username   TEXT PRIMARY KEY,
            email      TEXT UNIQUE,
            full_name  TEXT,
            pass_hash  TEXT NOT NULL,
            salt       TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now'))
        )
    )")) return false;

    // Sessions  ← NEW
    if (!q.exec(R"(
        CREATE TABLE IF NOT EXISTS sessions (
            id         TEXT PRIMARY KEY,
            username   TEXT NOT NULL,
            title      TEXT NOT NULL DEFAULT 'New chat',
            created_at TEXT NOT NULL
        )
    )")) return false;

    if (!q.exec(R"(
        CREATE INDEX IF NOT EXISTS idx_sessions_user
        ON sessions(username, created_at DESC)
    )")) return false;

    // Notes table
    if (!q.exec(R"(
        CREATE TABLE IF NOT EXISTS notes (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            username   TEXT NOT NULL,
            content    TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now'))
        )
    )")) return false;

    // Chat messages — add session_id column if it doesn't exist yet
    if (!q.exec(R"(
        CREATE TABLE IF NOT EXISTS chat_messages (
            id         INTEGER PRIMARY KEY AUTOINCREMENT,
            username   TEXT NOT NULL,
            session_id TEXT,
            role       TEXT NOT NULL,
            content    TEXT NOT NULL,
            created_at TEXT NOT NULL DEFAULT (datetime('now'))
        )
    )")) return false;

    // Migration: add session_id to existing table if column is absent
    QSqlQuery col(db);
    col.exec("PRAGMA table_info(chat_messages)");
    bool hasSessionId = false;
    while (col.next()) {
        if (col.value(1).toString() == QLatin1String("session_id")) {
            hasSessionId = true;
            break;
        }
    }
    if (!hasSessionId)
        q.exec("ALTER TABLE chat_messages ADD COLUMN session_id TEXT");

    if (!q.exec(R"(
        CREATE INDEX IF NOT EXISTS idx_chat_user_time
        ON chat_messages(username, created_at)
    )")) return false;

    if (!q.exec(R"(
        CREATE INDEX IF NOT EXISTS idx_chat_session
        ON chat_messages(session_id, created_at)
    )")) return false;

    return true;
}

bool DatabaseManager::ensureDefaultUser()
{
    QSqlQuery q(db);
    q.prepare("SELECT COUNT(1) FROM users");
    if (!q.exec() || !q.next()) return false;
    if (q.value(0).toInt() > 0) return true;

    const QString salt = randomSaltHex(16);
    const QString hash = hashPasswordHex(QStringLiteral("admin"), salt);
    QSqlQuery ins(db);
    ins.prepare("INSERT INTO users(username, pass_hash, salt) VALUES(?,?,?)");
    ins.addBindValue(QStringLiteral("admin"));
    ins.addBindValue(hash);
    ins.addBindValue(salt);
    return ins.exec();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Auth
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::checkCredentials(const QString &username, const QString &password)
{
    if (!init()) return false;
    QSqlQuery q(db);
    q.prepare("SELECT pass_hash, salt FROM users WHERE username = ?");
    q.addBindValue(username.trimmed());
    if (!q.exec() || !q.next()) return false;
    return hashPasswordHex(password, q.value(1).toString()) == q.value(0).toString();
}

bool DatabaseManager::registerUser(const QString &username, const QString &password,
                                   const QString &email,    const QString &fullName)
{
    if (!init()) return false;

    QSqlQuery c(db);
    c.prepare("SELECT COUNT(1) FROM users WHERE username = ?");
    c.addBindValue(username.trimmed());
    if (!c.exec() || !c.next() || c.value(0).toInt() > 0) return false;

    QSqlQuery e(db);
    e.prepare("SELECT COUNT(1) FROM users WHERE email = ?");
    e.addBindValue(email.trimmed());
    if (!e.exec() || !e.next() || e.value(0).toInt() > 0) return false;

    const QString salt = randomSaltHex();
    const QString hash = hashPasswordHex(password, salt);

    QSqlQuery ins(db);
    ins.prepare("INSERT INTO users(username, email, full_name, pass_hash, salt) "
                "VALUES(?,?,?,?,?)");
    ins.addBindValue(username.trimmed());
    ins.addBindValue(email.trimmed());
    ins.addBindValue(fullName.trimmed());
    ins.addBindValue(hash);
    ins.addBindValue(salt);
    return ins.exec();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Sessions
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::createSession(const QString &username, const QString &sessionId,
                                    const QString &title,   const QString &created)
{
    if (!init()) return false;
    QSqlQuery q(db);
    q.prepare("INSERT INTO sessions(id, username, title, created_at) VALUES(?,?,?,?)");
    q.addBindValue(sessionId);
    q.addBindValue(username.trimmed());
    q.addBindValue(title);
    q.addBindValue(created);
    return q.exec();
}

QVector<Session> DatabaseManager::sessionsForUser(const QString &username)
{
    QVector<Session> list;
    if (!init()) return list;
    QSqlQuery q(db);
    q.prepare("SELECT id, title, created_at FROM sessions "
              "WHERE username = ? ORDER BY created_at DESC LIMIT 50");
    q.addBindValue(username.trimmed());
    if (!q.exec()) return list;
    while (q.next())
        list.append({ q.value(0).toString(),
                     q.value(1).toString(),
                     q.value(2).toString() });
    return list;
}

void DatabaseManager::deleteSession(const QString &username, const QString &sessionId)
{
    if (!init()) return;
    QSqlQuery q(db);
    q.prepare("DELETE FROM sessions WHERE id = ? AND username = ?");
    q.addBindValue(sessionId);
    q.addBindValue(username.trimmed());
    q.exec();
    QSqlQuery q2(db);
    q2.prepare("DELETE FROM chat_messages WHERE session_id = ? AND username = ?");
    q2.addBindValue(sessionId);
    q2.addBindValue(username.trimmed());
    q2.exec();
}

void DatabaseManager::renameSession(const QString &sessionId, const QString &title)
{
    if (!init()) return;
    QSqlQuery q(db);
    q.prepare("UPDATE sessions SET title = ? WHERE id = ?");
    q.addBindValue(title);
    q.addBindValue(sessionId);
    q.exec();
}

// ─────────────────────────────────────────────────────────────────────────────
//  Chat messages
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::insertChatMessage(const QString &username, const QString &role,
                                        const QString &content, const QString &sessionId)
{
    if (!init()) return false;
    QSqlQuery q(db);
    q.prepare("INSERT INTO chat_messages(username, session_id, role, content) "
              "VALUES(?,?,?,?)");
    q.addBindValue(username.trimmed());
    q.addBindValue(sessionId.isEmpty() ? QVariant() : QVariant(sessionId));
    q.addBindValue(role);
    q.addBindValue(content);
    return q.exec();
}

QVector<DatabaseManager::ChatMessageRow>
DatabaseManager::chatMessagesForUser(const QString &username,
                                     const QString &sessionId,
                                     int maxRows)
{
    QVector<ChatMessageRow> rows;
    if (!init()) return rows;
    QSqlQuery q(db);
    if (!sessionId.isEmpty()) {
        q.prepare("SELECT role, content FROM chat_messages "
                  "WHERE username = ? AND session_id = ? "
                  "ORDER BY created_at ASC LIMIT ?");
        q.addBindValue(username.trimmed());
        q.addBindValue(sessionId);
        q.addBindValue(maxRows);
    } else {
        q.prepare("SELECT role, content FROM chat_messages "
                  "WHERE username = ? "
                  "ORDER BY created_at ASC LIMIT ?");
        q.addBindValue(username.trimmed());
        q.addBindValue(maxRows);
    }
    if (!q.exec()) return rows;
    while (q.next())
        rows.append({ q.value(0).toString(), q.value(1).toString() });
    return rows;
}

QVector<DatabaseManager::ChatMessageRow>
DatabaseManager::searchMessages(const QString &username,
                                const QString &keyword,
                                const QString &sessionId)
{
    QVector<ChatMessageRow> rows;
    if (!init() || keyword.trimmed().isEmpty()) return rows;

    const QString pattern = QLatin1Char('%') + keyword.trimmed() + QLatin1Char('%');
    QSqlQuery q(db);
    if (!sessionId.isEmpty()) {
        q.prepare("SELECT role, content FROM chat_messages "
                  "WHERE username = ? AND session_id = ? AND content LIKE ? "
                  "ORDER BY created_at ASC LIMIT 200");
        q.addBindValue(username.trimmed());
        q.addBindValue(sessionId);
        q.addBindValue(pattern);
    } else {
        q.prepare("SELECT role, content FROM chat_messages "
                  "WHERE username = ? AND content LIKE ? "
                  "ORDER BY created_at ASC LIMIT 200");
        q.addBindValue(username.trimmed());
        q.addBindValue(pattern);
    }
    if (!q.exec()) return rows;
    while (q.next())
        rows.append({ q.value(0).toString(), q.value(1).toString() });
    return rows;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Crypto helpers
// ─────────────────────────────────────────────────────────────────────────────
QString DatabaseManager::randomSaltHex(int bytes)
{
    QByteArray buf(bytes, 0);
    for (int i = 0; i < bytes; ++i)
        buf[i] = static_cast<char>(QRandomGenerator::global()->generate() & 0xFF);
    return QString::fromLatin1(buf.toHex());
}

QString DatabaseManager::hashPasswordHex(const QString &password, const QString &saltHex)
{
    const QByteArray salt  = QByteArray::fromHex(saltHex.toLatin1());
    const QByteArray input = salt + password.toUtf8();
    return QString::fromLatin1(
        QCryptographicHash::hash(input, QCryptographicHash::Sha256).toHex());
}

// ─────────────────────────────────────────────────────────────────────────────
//  Notes
// ─────────────────────────────────────────────────────────────────────────────
bool DatabaseManager::insertNote(const QString &username, const QString &content)
{
    if (!init()) return false;
    QSqlQuery q(db);
    q.prepare("INSERT INTO notes(username, content, created_at) VALUES(?,?,datetime('now'))");
    q.addBindValue(username.trimmed());
    q.addBindValue(content.trimmed());
    return q.exec();
}

QVector<Note> DatabaseManager::notesForUser(const QString &username)
{
    QVector<Note> list;
    if (!init()) return list;
    QSqlQuery q(db);
    q.prepare("SELECT id, content, created_at FROM notes WHERE username = ? ORDER BY created_at DESC");
    q.addBindValue(username.trimmed());
    if (!q.exec()) return list;
    while (q.next()) {
        list.append({
            q.value(0).toInt(),
            q.value(1).toString(),
            q.value(2).toString()
        });
    }
    return list;
}

void DatabaseManager::deleteNote(int noteId)
{
    if (!init()) return;
    QSqlQuery q(db);
    q.prepare("DELETE FROM notes WHERE id = ?");
    q.addBindValue(noteId);
    q.exec();
}

void DatabaseManager::clearNotes(const QString &username)
{
    if (!init()) return;
    QSqlQuery q(db);
    q.prepare("DELETE FROM notes WHERE username = ?");
    q.addBindValue(username.trimmed());
    q.exec();
}
