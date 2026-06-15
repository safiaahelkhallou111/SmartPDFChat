#include "pdfattachmentbar.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QStyle>
#include <QVBoxLayout>

PdfAttachmentBar::PdfAttachmentBar(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("pdfAttachmentBar"));
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    setFixedHeight(38);

    auto *lay = new QHBoxLayout(this);
    lay->setContentsMargins(14, 0, 10, 0);
    lay->setSpacing(10);

    m_iconLabel = new QLabel(QStringLiteral("📄"), this);
    m_iconLabel->setObjectName(QStringLiteral("pdfBarIcon"));
    m_iconLabel->setFixedWidth(20);

    m_nameLabel = new QLabel(this);
    m_nameLabel->setObjectName(QStringLiteral("pdfBarName"));
    m_nameLabel->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);
    m_nameLabel->setWordWrap(false);

    m_progressBar = new QProgressBar(this);
    m_progressBar->setObjectName(QStringLiteral("pdfBarProgress"));
    m_progressBar->setRange(0, 100);
    m_progressBar->setValue(0);
    m_progressBar->setFixedHeight(4);
    m_progressBar->setTextVisible(false);
    m_progressBar->hide();

    m_removeButton = new QPushButton(QStringLiteral("✕"), this);
    m_removeButton->setObjectName(QStringLiteral("pdfBarRemove"));
    m_removeButton->setFixedSize(24, 24);
    m_removeButton->setCursor(Qt::PointingHandCursor);
    m_removeButton->setToolTip(tr("Remove document"));
    m_removeButton->hide();

    // Vertical sub-layout for name + progress
    auto *textCol = new QVBoxLayout();
    textCol->setSpacing(3);
    textCol->setContentsMargins(0,0,0,0);
    textCol->addWidget(m_nameLabel);
    textCol->addWidget(m_progressBar);

    lay->addWidget(m_iconLabel);
    lay->addLayout(textCol, 1);
    lay->addWidget(m_removeButton);

    connect(m_removeButton, &QPushButton::clicked, this, &PdfAttachmentBar::onRemoveClicked);

    hide(); // starts hidden
}

// ─────────────────────────────────────────────────────────────────────────────

void PdfAttachmentBar::showUploading(const QString &fileName)
{
    m_docId.clear();
    applyState(QStringLiteral("⏳"),
               tr("Uploading %1…").arg(fileName),
               true, false,
               QStringLiteral("uploading"));
    m_progressBar->setValue(0);
    show();
}

void PdfAttachmentBar::showReady(const QString &fileName, const QString &docId)
{
    m_docId = docId;
    applyState(QStringLiteral("📄"),
               fileName,
               false, true,
               QStringLiteral("ready"));
}

void PdfAttachmentBar::showError(const QString &message)
{
    m_docId.clear();
    applyState(QStringLiteral("⚠️"),
               message,
               false, true,
               QStringLiteral("error"));
}

void PdfAttachmentBar::reset()
{
    m_docId.clear();
    hide();
}

void PdfAttachmentBar::setProgress(int percent)
{
    m_progressBar->setValue(percent);
}

// ─────────────────────────────────────────────────────────────────────────────

void PdfAttachmentBar::onRemoveClicked()
{
    reset();
    emit removeRequested();
}

void PdfAttachmentBar::applyState(const QString &icon,
                                  const QString &text,
                                  bool           showProgress,
                                  bool           showRemove,
                                  const QString &styleClass)
{
    m_iconLabel->setText(icon);
    m_nameLabel->setText(text);
    m_progressBar->setVisible(showProgress);
    m_removeButton->setVisible(showRemove);

    // Update dynamic property for QSS theming
    setProperty("state", styleClass);
    style()->unpolish(this);
    style()->polish(this);

    show();
}
