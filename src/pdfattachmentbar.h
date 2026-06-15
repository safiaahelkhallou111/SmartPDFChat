#pragma once

#include <QWidget>
#include <QString>

class QLabel;
class QProgressBar;
class QPushButton;

// ─────────────────────────────────────────────────────────────────────────────
//  PdfAttachmentBar
//  A slim animated bar shown above the composer when a PDF is attached.
//  States:  Hidden → Uploading (progress) → Ready (doc name + remove btn)
//           → Error (red banner)
// ─────────────────────────────────────────────────────────────────────────────
class PdfAttachmentBar : public QWidget
{
    Q_OBJECT

public:
    explicit PdfAttachmentBar(QWidget *parent = nullptr);

    void showUploading(const QString &fileName);
    void showReady(const QString &fileName, const QString &docId);
    void showError(const QString &message);
    void reset();

    // Returns the current doc_id (empty if none)
    QString currentDocId() const { return m_docId; }
    bool    hasDocument()  const { return !m_docId.isEmpty(); }

signals:
    void removeRequested();   // user clicked ✕

private slots:
    void onRemoveClicked();

public slots:
    void setProgress(int percent);

private:
    QLabel       *m_iconLabel     = nullptr;
    QLabel       *m_nameLabel     = nullptr;
    QProgressBar *m_progressBar   = nullptr;
    QPushButton  *m_removeButton  = nullptr;

    QString m_docId;

    void applyState(const QString &icon,
                    const QString &text,
                    bool           showProgress,
                    bool           showRemove,
                    const QString &styleClass);
};
