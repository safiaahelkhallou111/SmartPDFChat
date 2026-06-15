#include "apiclient.h"

#include <QFile>
#include <QFileInfo>
#include <QHttpMultiPart>
#include <QHttpPart>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QNetworkRequest>
#include <QUrl>
#include <QDebug>

ApiClient::ApiClient(QObject *parent)
    : QObject(parent)
    , m_nam(new QNetworkAccessManager(this))
{}

void ApiClient::setBaseUrl(const QString &url)
{
    m_baseUrl = url.endsWith(QLatin1Char('/')) ? url.chopped(1) : url;
}

// ─────────────────────────────────────────────────────────────────────────────
//  Chat streaming
// ─────────────────────────────────────────────────────────────────────────────
void ApiClient::sendMessage(const QString &question,
                            const QStringList &docIds,
                            int k)
{
    abort();
    m_sseBuffer.clear();
    m_responseBuffer.clear();

    const QUrl url { m_baseUrl + QLatin1String("/api/v1/chat/stream") };
    QNetworkRequest req(url);
    req.setHeader(QNetworkRequest::ContentTypeHeader, QLatin1String("application/json"));
    req.setRawHeader("Accept", "text/event-stream");
    req.setRawHeader("Cache-Control", "no-cache");
    req.setTransferTimeout(120'000);

    QJsonObject body;
    body[QStringLiteral("question")] = question;
    body[QStringLiteral("k")]        = k;
    QJsonArray ids;
    for (const QString &id : docIds) ids.append(id);
    body[QStringLiteral("doc_ids")] = ids;

    m_activeReply = m_nam->post(req, QJsonDocument(body).toJson(QJsonDocument::Compact));

    connect(m_activeReply, &QNetworkReply::readyRead, this, &ApiClient::onChatReadyRead);
    connect(m_activeReply, &QNetworkReply::finished,  this, &ApiClient::onChatFinished);
}

void ApiClient::abort()
{
    if (m_activeReply)
    {
        m_activeReply->abort();
        m_activeReply->deleteLater();
        m_activeReply = nullptr;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  PDF upload
// ─────────────────────────────────────────────────────────────────────────────
void ApiClient::uploadPdf(const QString &filePath)
{
    if (m_uploadReply) return;

    QFile *file = new QFile(filePath);
    if (!file->open(QIODevice::ReadOnly))
    {
        delete file;
        emit pdfUploadFailed(tr("Cannot open file: %1").arg(filePath));
        return;
    }

    const QString fileName = QFileInfo(filePath).fileName();
    emit pdfUploadStarted(fileName);

    auto *multiPart = new QHttpMultiPart(QHttpMultiPart::FormDataType);
    QHttpPart filePart;
    filePart.setHeader(QNetworkRequest::ContentTypeHeader,
                       QVariant(QLatin1String("application/pdf")));
    filePart.setHeader(QNetworkRequest::ContentDispositionHeader,
                       QVariant(QString(QLatin1String(
                                            "form-data; name=\"file\"; filename=\"%1\"")).arg(fileName)));
    filePart.setBodyDevice(file);
    file->setParent(multiPart);
    multiPart->append(filePart);

    const QUrl url { m_baseUrl + QLatin1String("/api/v1/documents/upload") };
    QNetworkRequest req(url);
    req.setTransferTimeout(120'000);

    m_uploadReply = m_nam->post(req, multiPart);
    multiPart->setParent(m_uploadReply);

    connect(m_uploadReply, &QNetworkReply::uploadProgress,
            this, &ApiClient::onUploadProgress);
    connect(m_uploadReply, &QNetworkReply::finished,
            this, &ApiClient::onUploadFinished);
}

// ─────────────────────────────────────────────────────────────────────────────
//  Private slots
// ─────────────────────────────────────────────────────────────────────────────
void ApiClient::onChatReadyRead()
{
    if (!m_activeReply) return;
    m_sseBuffer += m_activeReply->readAll();
    processSSEBuffer();
}

void ApiClient::onChatFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;
    reply->deleteLater();

    m_sseBuffer += reply->readAll();
    processSSEBuffer();

    if (reply == m_activeReply)
        m_activeReply = nullptr;

    if (reply->error() != QNetworkReply::NoError &&
        reply->error() != QNetworkReply::OperationCanceledError &&
        reply->error() != QNetworkReply::RemoteHostClosedError)
    {
        emit errorOccurred(
            tr("Network error — %1\nMake sure the backend is running at %2.")
                .arg(reply->errorString(), m_baseUrl));
        return;
    }

    emit responseFinished(m_responseBuffer);
    m_responseBuffer.clear();
    m_sseBuffer.clear();
}

void ApiClient::onUploadProgress(qint64 sent, qint64 total)
{
    if (total > 0)
        emit pdfUploadProgress(static_cast<int>(sent * 100 / total));
}

void ApiClient::onUploadFinished()
{
    auto *reply = qobject_cast<QNetworkReply *>(sender());
    if (!reply) return;
    reply->deleteLater();

    if (reply == m_uploadReply)
        m_uploadReply = nullptr;

    if (reply->error() != QNetworkReply::NoError)
    {
        emit pdfUploadFailed(tr("Upload failed — %1").arg(reply->errorString()));
        return;
    }

    const QByteArray body = reply->readAll();
    const QJsonDocument doc = QJsonDocument::fromJson(body);
    QString docId   = QStringLiteral("unknown");
    QString fileName;

    if (!doc.isNull() && doc.isObject())
    {
        const QJsonObject obj = doc.object();
        docId    = obj.value(QLatin1String("doc_id")).toString(docId);
        fileName = obj.value(QLatin1String("filename")).toString();
    }

    emit pdfUploaded(docId, fileName);
}

// ─────────────────────────────────────────────────────────────────────────────
//  SSE parser  — handles both \n and \r\n line endings, and double-newline
//  event separators used by sse_starlette
// ─────────────────────────────────────────────────────────────────────────────
void ApiClient::processSSEBuffer()
{
    // Normalise \r\n → \n
    m_sseBuffer.replace("\r\n", "\n");

    while (true)
    {
        // Find end of one SSE line (single \n)
        const int nl = m_sseBuffer.indexOf('\n');
        if (nl == -1) break;

        QByteArray line = m_sseBuffer.left(nl).trimmed();
        m_sseBuffer.remove(0, nl + 1);

        if (line.isEmpty()) continue;  // blank line = event separator, skip

        if (!line.startsWith("data:")) continue;

        // Strip "data:" prefix (with or without space)
        QByteArray payload = line.mid(5);
        if (payload.startsWith(' ')) payload = payload.mid(1);

        // "[DONE]" sentinel used by some backends
        if (payload == "[DONE]")
        {
            emit responseFinished(m_responseBuffer);
            return;
        }

        const QJsonDocument jdoc = QJsonDocument::fromJson(payload);
        if (jdoc.isNull() || !jdoc.isObject()) continue;

        const QJsonObject obj  = jdoc.object();
        const QString     type = obj.value(QStringLiteral("type")).toString();

        if (type == QLatin1String("token"))
        {
            const QString token = obj.value(QStringLiteral("content")).toString();
            if (!token.isEmpty())
            {
                m_responseBuffer.append(token);
                emit tokenReceived(token);
            }
        }
        else if (type == QLatin1String("done"))
        {
            qDebug() << "[ApiClient] SSE done received.";
            // responseFinished emitted in onChatFinished
        }
        else if (type == QLatin1String("error"))
        {
            emit errorOccurred(obj.value(QLatin1String("content")).toString());
        }
    }
}
