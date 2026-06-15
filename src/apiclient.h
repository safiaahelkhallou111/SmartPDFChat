#pragma once

#include <QObject>
#include <QString>
#include <QStringList>
#include <QByteArray>
#include <QNetworkAccessManager>
#include <QNetworkReply>

class ApiClient : public QObject
{
    Q_OBJECT

public:
    explicit ApiClient(QObject *parent = nullptr);

    // Chat — pass active doc_ids so the RAG can filter by document
    void sendMessage(const QString &question,
                     const QStringList &docIds = {},
                     int k = 5);
    void abort();
    bool isBusy() const { return m_activeReply != nullptr; }

    // PDF upload
    void uploadPdf(const QString &filePath);

    // Config
    void setBaseUrl(const QString &url);
    QString baseUrl() const { return m_baseUrl; }

signals:
    void tokenReceived(const QString &token);
    void responseFinished(const QString &fullText);
    void errorOccurred(const QString &message);

    void pdfUploadStarted(const QString &fileName);
    void pdfUploadProgress(int percent);
    void pdfUploaded(const QString &docId, const QString &fileName);
    void pdfUploadFailed(const QString &message);

    void backendReachable(bool reachable);

private slots:
    void onChatReadyRead();
    void onChatFinished();
    void onUploadFinished();
    void onUploadProgress(qint64 sent, qint64 total);

private:
    QNetworkAccessManager *m_nam         = nullptr;
    QNetworkReply         *m_activeReply = nullptr;
    QNetworkReply         *m_uploadReply = nullptr;

    QString    m_baseUrl { QStringLiteral("http://localhost:8000") };
    QByteArray m_sseBuffer;
    QString    m_responseBuffer;

    void processSSEBuffer();
};
