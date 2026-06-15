#include "sessionmanager.h"
#include "databasemanager.h"

#include <QDateTime>
#include <QUuid>

SessionManager::SessionManager(DatabaseManager *db, QObject *parent)
    : QObject(parent), m_db(db)
{}

QString SessionManager::createSession(const QString &username)
{
    const QString id = QUuid::createUuid().toString(QUuid::WithoutBraces);
    const QString title = tr("New chat");
    const QString created = QDateTime::currentDateTime().toString(Qt::ISODate);

    if (m_db->init())
        m_db->createSession(username, id, title, created);

    Session s { id, title, created };
    m_activeId = id;
    emit sessionCreated(s);
    return id;
}

QVector<Session> SessionManager::sessionsForUser(const QString &username)
{
    if (!m_db->init()) return {};
    return m_db->sessionsForUser(username);
}

void SessionManager::deleteSession(const QString &sessionId,
                                   const QString &username)
{
    if (m_db->init())
        m_db->deleteSession(username, sessionId);
    emit sessionDeleted(sessionId);
}

void SessionManager::renameSession(const QString &sessionId,
                                   const QString &title)
{
    if (m_db->init())
        m_db->renameSession(sessionId, title);
}
