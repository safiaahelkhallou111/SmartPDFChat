#include "noteswidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QFileDialog>
#include <QTextDocument>
#include <QPdfWriter>
#include <QDateTime>
#include <QDebug>

NotesWidget::NotesWidget(DatabaseManager *db, QWidget *parent)
    : QWidget(parent), m_db(db)
{
    setObjectName(QStringLiteral("notesRoot"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto *mainLay = new QVBoxLayout(this);
    mainLay->setContentsMargins(30, 24, 30, 30);
    mainLay->setSpacing(20);

    // ── Header ────────────────────────────────────────────────────────────────
    auto *headerLay = new QHBoxLayout();
    headerLay->setSpacing(10);

    auto *title = new QLabel(tr("Saved Notes"), this);
    title->setObjectName(QStringLiteral("notesTitle"));
    headerLay->addWidget(title);
    headerLay->addStretch();

    auto *pdfBtn = new QPushButton(tr("Export PDF"), this);
    pdfBtn->setObjectName(QStringLiteral("primaryButton"));
    pdfBtn->setCursor(Qt::PointingHandCursor);
    pdfBtn->setMinimumHeight(38);
    connect(pdfBtn, &QPushButton::clicked, this, &NotesWidget::exportToPdf);
    headerLay->addWidget(pdfBtn);

    auto *clearBtn = new QPushButton(tr("Clear All"), this);
    clearBtn->setObjectName(QStringLiteral("secondaryButton"));
    clearBtn->setCursor(Qt::PointingHandCursor);
    clearBtn->setMinimumHeight(38);
    connect(clearBtn, &QPushButton::clicked, this, &NotesWidget::clearAllNotes);
    headerLay->addWidget(clearBtn);

    mainLay->addLayout(headerLay);

    // ── Scroll Area for Notes ─────────────────────────────────────────────────
    auto *scroll = new QScrollArea(this);
    scroll->setObjectName(QStringLiteral("notesScrollArea"));
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("background:transparent;"));

    m_notesContainerWidget = new QWidget();
    m_notesContainerWidget->setObjectName(QStringLiteral("notesContainer"));
    m_notesContainerWidget->setStyleSheet(QStringLiteral("background:transparent;"));

    m_notesContainerLayout = new QVBoxLayout(m_notesContainerWidget);
    m_notesContainerLayout->setContentsMargins(0, 0, 0, 0);
    m_notesContainerLayout->setSpacing(12);

    m_emptyLabel = new QLabel(tr("No saved notes yet.\nClick the star icon ★ at the end of any AI response in the Chat to save notes."), m_notesContainerWidget);
    m_emptyLabel->setObjectName(QStringLiteral("notesEmptyLabel"));
    m_emptyLabel->setAlignment(Qt::AlignCenter);
    m_notesContainerLayout->addWidget(m_emptyLabel);

    m_notesContainerLayout->addStretch(1);

    scroll->setWidget(m_notesContainerWidget);
    mainLay->addWidget(scroll, 1);
}

void NotesWidget::setUsername(const QString &username)
{
    m_username = username.trimmed();
    loadNotes();
}

void NotesWidget::loadNotes()
{
    // Clear existing widgets except stretch
    QLayoutItem *child;
    while (m_notesContainerLayout->count() > 0) {
        child = m_notesContainerLayout->takeAt(0);
        if (child->widget()) {
            child->widget()->deleteLater();
        }
        delete child;
    }

    if (m_username.isEmpty() || !m_db->init()) {
        m_notesContainerLayout->addStretch(1);
        return;
    }

    auto notes = m_db->notesForUser(m_username);

    if (notes.isEmpty()) {
        m_emptyLabel = new QLabel(tr("No saved notes yet.\nClick the star icon ★ at the end of any AI response in the Chat to save notes."), m_notesContainerWidget);
        m_emptyLabel->setObjectName(QStringLiteral("notesEmptyLabel"));
        m_emptyLabel->setAlignment(Qt::AlignCenter);
        m_notesContainerLayout->addWidget(m_emptyLabel);
    } else {
        for (const auto &note : notes) {
            auto *card = new QWidget(m_notesContainerWidget);
            card->setObjectName(QStringLiteral("noteCard"));
            card->setAttribute(Qt::WA_StyledBackground, true);

            auto *cardLay = new QVBoxLayout(card);
            cardLay->setContentsMargins(16, 14, 16, 14);
            cardLay->setSpacing(8);

            // Row for meta and delete button
            auto *topRow = new QHBoxLayout();
            auto *dateLabel = new QLabel(note.created, card);
            dateLabel->setObjectName(QStringLiteral("noteMeta"));

            auto *delBtn = new QPushButton(QStringLiteral("✕"), card);
            delBtn->setObjectName(QStringLiteral("noteDeleteBtn"));
            delBtn->setCursor(Qt::PointingHandCursor);
            delBtn->setFixedSize(20, 20);

            const int nid = note.id;
            connect(delBtn, &QPushButton::clicked, this, [this, nid]() {
                deleteSingleNote(nid);
            });

            topRow->addWidget(dateLabel, 1);
            topRow->addWidget(delBtn);
            cardLay->addLayout(topRow);

            auto *contentLabel = new QLabel(note.content, card);
            contentLabel->setObjectName(QStringLiteral("noteText"));
            contentLabel->setWordWrap(true);
            contentLabel->setTextFormat(Qt::MarkdownText); // Supports Markdown!
            cardLay->addWidget(contentLabel);

            m_notesContainerLayout->addWidget(card);
        }
    }

    m_notesContainerLayout->addStretch(1);
}

void NotesWidget::deleteSingleNote(int noteId)
{
    m_db->deleteNote(noteId);
    loadNotes();
}

void NotesWidget::clearAllNotes()
{
    if (m_username.isEmpty()) return;
    m_db->clearNotes(m_username);
    loadNotes();
}

void NotesWidget::exportToPdf()
{
    if (m_username.isEmpty()) return;
    auto notes = m_db->notesForUser(m_username);
    if (notes.isEmpty()) return;

    QString filePath = QFileDialog::getSaveFileName(
        this, tr("Export Notes as PDF"), QString(), tr("PDF Files (*.pdf)"));
    if (filePath.isEmpty()) return;

    QString html = QStringLiteral(
        "<html><head><style>"
        "body { font-family: 'Segoe UI', Arial, sans-serif; color: #1e293b; margin: 40px; background-color: #ffffff; }"
        "h1 { text-align: center; color: #0f172a; border-bottom: 2px solid #3b82f6; padding-bottom: 12px; margin-bottom: 30px; font-weight: bold; }"
        ".note { border: 1px solid #e2e8f0; border-left: 5px solid #3b82f6; padding: 18px; margin-bottom: 20px; border-radius: 6px; background-color: #f8fafc; page-break-inside: avoid; }"
        ".date { font-size: 11px; color: #64748b; font-weight: bold; margin-bottom: 6px; text-transform: uppercase; letter-spacing: 0.5px; }"
        ".content { font-size: 13px; line-height: 1.6; color: #334155; white-space: pre-wrap; font-family: 'Segoe UI', sans-serif; }"
        "</style></head><body>"
        "<h1>My SmartPDF Study Notes</h1>"
    );

    for (const auto &note : notes) {
        html += QStringLiteral(
            "<div class='note'>"
            "<div class='date'>%1</div>"
            "<div class='content'>%2</div>"
            "</div>"
        ).arg(note.created, note.content.toHtmlEscaped().replace("\n", "<br/>"));
    }

    html += QStringLiteral("</body></html>");

    QTextDocument doc;
    doc.setHtml(html);

    QPdfWriter writer(filePath);
    writer.setPageSize(QPageSize(QPageSize::A4));
    writer.setPageMargins(QMarginsF(15, 15, 15, 15));

    doc.print(&writer);
}
