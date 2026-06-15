#include "chatwidget.h"
#include "markdownrenderer.h"

#include <QEvent>
#include <QFileDialog>
#include <QFrame>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QSizePolicy>
#include <QStringList>
#include <QStyle>
#include <QTextBrowser>
#include <QTextCursor>
#include <QTimer>
#include <QVBoxLayout>
#include <QUrlQuery>

ChatWidget::ChatWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("chatRoot"));
    setAttribute(Qt::WA_StyledBackground, true);

    m_sessionMgr = new SessionManager(&m_db, this);

    m_rootLayout = new QVBoxLayout(this);
    m_rootLayout->setContentsMargins(20, 10, 20, 18);
    m_rootLayout->setSpacing(14);

    // Back button row at the top
    auto *backRow = new QHBoxLayout();
    backRow->setContentsMargins(0, 0, 0, 0);

    auto *backButton = new QPushButton(tr("← Back to Dashboard"), this);
    backButton->setObjectName(QStringLiteral("chatBackButton"));
    backButton->setCursor(Qt::PointingHandCursor);
    backButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
    backButton->setStyleSheet(QStringLiteral(
        "QPushButton#chatBackButton {"
        "  background: transparent;"
        "  color: #ccdaef;"
        "  font-size: 13px;"
        "  font-weight: 600;"
        "  border: none;"
        "  padding: 4px 8px;"
        "}"
        "QPushButton#chatBackButton:hover {"
        "  color: #60a5fa;"
        "}"
    ));
    connect(backButton, &QPushButton::clicked, this, &ChatWidget::backToDashboardRequested);
    backRow->addWidget(backButton);
    backRow->addStretch();
    m_rootLayout->addLayout(backRow);

    // ── Composer Frame (shared between both states) ────────────────────────────
    m_composerFrame = new QFrame(this);
    m_composerFrame->setObjectName(QStringLiteral("chatComposerFrame"));
    m_composerFrame->setMinimumWidth(720);
    m_composerFrame->setMaximumWidth(720);
    auto *composerLay = new QVBoxLayout(m_composerFrame);
    composerLay->setContentsMargins(10, 6, 10, 6);
    composerLay->setSpacing(4);

    m_composer = new QPlainTextEdit(m_composerFrame);
    m_composer->setObjectName(QStringLiteral("chatComposer"));
    m_composer->setPlaceholderText(
        tr("Ask anything\u2026 (Enter to send \u00b7 Shift+Enter for newline)"));
    m_composer->setFixedHeight(28);
    m_composer->setTabChangesFocus(false);
    m_composer->installEventFilter(this);
    composerLay->addWidget(m_composer);

    m_attachmentBar = new PdfAttachmentBar(m_composerFrame);
    composerLay->addWidget(m_attachmentBar);

    auto *actionsRow = new QHBoxLayout();
    actionsRow->setContentsMargins(0, 0, 0, 0);
    actionsRow->setSpacing(10);

    m_attachButton = new QPushButton(tr("+ Attach PDF"), m_composerFrame);
    m_attachButton->setObjectName(QStringLiteral("chatAttachButton"));
    m_attachButton->setCursor(Qt::PointingHandCursor);
    m_attachButton->setFixedHeight(22);
    m_attachButton->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

    m_sendButton = new QPushButton(tr("\u27a4"), m_composerFrame);
    m_sendButton->setObjectName(QStringLiteral("chatSendButton"));
    m_sendButton->setCursor(Qt::PointingHandCursor);
    m_sendButton->setFixedSize(24, 24);

    actionsRow->addWidget(m_attachButton);
    actionsRow->addStretch();
    actionsRow->addWidget(m_sendButton);
    composerLay->addLayout(actionsRow);

    // ── History Frame ─────────────────────────────────────────────────────────
    m_historyFrame = new QFrame(this);
    m_historyFrame->setObjectName(QStringLiteral("chatHistoryFrame"));
    auto *historyLay = new QVBoxLayout(m_historyFrame);
    historyLay->setContentsMargins(12, 12, 12, 8);
    historyLay->setSpacing(6);

    m_historyBrowser = new QTextBrowser(m_historyFrame);
    m_historyBrowser->setObjectName(QStringLiteral("chatHistory"));
    m_historyBrowser->setReadOnly(true);
    m_historyBrowser->setOpenLinks(false);

    m_typingWidget = new QWidget(m_historyFrame);
    m_typingWidget->setVisible(false);
    auto *typingRow = new QHBoxLayout(m_typingWidget);
    typingRow->setContentsMargins(8, 4, 8, 4);
    m_typingLabel = new QLabel(QStringLiteral("Private-AI is typing"), m_typingWidget);
    m_typingLabel->setObjectName(QStringLiteral("typingLabel"));
    typingRow->addWidget(m_typingLabel);
    typingRow->addStretch();

    historyLay->addWidget(m_historyBrowser, 1);
    historyLay->addWidget(m_typingWidget);

    // ── Welcome Container (empty state) ───────────────────────────────────────
    m_welcomeContainer = new QWidget(this);
    m_welcomeContainer->setObjectName(QStringLiteral("chatWelcomeContainer"));
    auto *welcomeLay = new QVBoxLayout(m_welcomeContainer);
    welcomeLay->setContentsMargins(20, 0, 20, 0);
    welcomeLay->setSpacing(32);

    welcomeLay->addStretch(2);

    m_greetingLabel = new QLabel(tr("Hi there, what\u2019s on your mind?"), m_welcomeContainer);
    m_greetingLabel->setObjectName(QStringLiteral("chatGreetingLabel"));
    m_greetingLabel->setAlignment(Qt::AlignCenter);
    m_greetingLabel->setWordWrap(true);
    welcomeLay->addWidget(m_greetingLabel);

    // composer will be inserted here dynamically in updateLayoutState
    welcomeLay->addStretch(3);

    // ── Initial state = empty (welcome) ──────────────────────────────────────
    m_rootLayout->addWidget(m_welcomeContainer, 1);
    m_rootLayout->addWidget(m_historyFrame, 1);
    m_rootLayout->addWidget(m_composerFrame, 0, Qt::AlignHCenter);
    updateLayoutState(true);

    // ── Typing timer ──────────────────────────────────────────────────────────
    m_typingTimer = new QTimer(this);
    m_typingTimer->setInterval(500);
    connect(m_typingTimer, &QTimer::timeout, this, &ChatWidget::onTypingTick);

    // ── Connections ───────────────────────────────────────────────────────────
    connect(&m_api, &ApiClient::tokenReceived,     this, &ChatWidget::onToken);
    connect(&m_api, &ApiClient::responseFinished,  this, &ChatWidget::onResponseFinished);
    connect(&m_api, &ApiClient::errorOccurred,     this, &ChatWidget::onApiError);
    connect(&m_api, &ApiClient::pdfUploadStarted,  this, &ChatWidget::onPdfUploadStarted);
    connect(&m_api, &ApiClient::pdfUploadProgress, this, &ChatWidget::onPdfUploadProgress);
    connect(&m_api, &ApiClient::pdfUploaded,       this, &ChatWidget::onPdfUploaded);
    connect(&m_api, &ApiClient::pdfUploadFailed,   this, &ChatWidget::onPdfUploadFailed);

    connect(m_sendButton,    &QPushButton::clicked, this, &ChatWidget::sendMessage);
    connect(m_attachButton,  &QPushButton::clicked, this, &ChatWidget::attachPdf);
    connect(m_attachmentBar, &PdfAttachmentBar::removeRequested,
            this, &ChatWidget::onAttachmentRemoved);
    connect(m_historyBrowser, &QTextBrowser::anchorClicked, this, &ChatWidget::onAnchorClicked);
}

// ── Layout state ──────────────────────────────────────────────────────────────
void ChatWidget::updateLayoutState(bool isEmpty)
{
    setProperty("empty", isEmpty);
    style()->unpolish(this);
    style()->polish(this);

    if (isEmpty) {
        // Welcome mode: show greeting + centred composer
        m_historyFrame->setVisible(false);
        m_welcomeContainer->setVisible(true);

        // Move composer into the welcome container layout (before last stretch)
        auto *welcomeLay = qobject_cast<QVBoxLayout*>(m_welcomeContainer->layout());
        if (welcomeLay && m_composerFrame->parent() != m_welcomeContainer) {
            m_rootLayout->removeWidget(m_composerFrame);
            // Insert before the trailing stretch (index = count-1)
            welcomeLay->insertWidget(welcomeLay->count() - 1, m_composerFrame, 0, Qt::AlignHCenter);
            m_composerFrame->setParent(m_welcomeContainer);
        }
    } else {
        // Active mode: show history + bottom-docked composer
        m_welcomeContainer->setVisible(false);
        m_historyFrame->setVisible(true);

        // Move composer back to the root layout (bottom)
        if (m_composerFrame->parent() != this) {
            auto *welcomeLay = qobject_cast<QVBoxLayout*>(m_welcomeContainer->layout());
            if (welcomeLay) welcomeLay->removeWidget(m_composerFrame);
            m_composerFrame->setParent(this);
            m_rootLayout->addWidget(m_composerFrame, 0, Qt::AlignHCenter);
        }
    }
}

// ── Public API ────────────────────────────────────────────────────────────────
void ChatWidget::setUsername(const QString &uname)
{
    m_username = uname.trimmed();

    // Set personalized greeting immediately
    const QString first = m_username.contains(QLatin1Char('@'))
        ? m_username.split(QLatin1Char('@')).first() : m_username;
    m_greetingLabel->setText(tr("Hi %1, what\u2019s on your mind?").arg(first));

    // Load or create default session
    auto sessions = m_sessionMgr->sessionsForUser(m_username);
    if (sessions.isEmpty())
        newSession();
    else
        loadSession(sessions.first().id);
}

void ChatWidget::loadSession(const QString &sessionId)
{
    m_activeSessionId = sessionId;
    m_sessionMgr->setActiveSession(sessionId);
    m_historyBrowser->clear();
    m_attachmentBar->reset();
    loadHistoryFromDb();
    scrollToBottom();
}

void ChatWidget::newSession()
{
    const QString id = m_sessionMgr->createSession(m_username);
    m_activeSessionId = id;
    m_historyBrowser->clear();
    m_attachmentBar->reset();
    // Update greeting with username
    if (!m_username.isEmpty()) {
        const QString first = m_username.contains(QLatin1Char('@'))
            ? m_username.split(QLatin1Char('@')).first() : m_username;
        m_greetingLabel->setText(tr("Hi %1, what\u2019s on your mind?").arg(first));
    }
    updateLayoutState(true);
    scrollToBottom();
    emit sessionsChanged();
}

// ── Event filter ──────────────────────────────────────────────────────────────
bool ChatWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_composer && event->type() == QEvent::KeyPress) {
        auto *kp = static_cast<QKeyEvent *>(event);
        if ((kp->key() == Qt::Key_Return || kp->key() == Qt::Key_Enter)
            && !(kp->modifiers() & Qt::ShiftModifier)) {
            sendMessage();
            return true;
        }
    }
    return QWidget::eventFilter(watched, event);
}

// ── Slots — user actions ──────────────────────────────────────────────────────
void ChatWidget::sendMessage()
{
    if (m_username.isEmpty()) {
        updateLayoutState(false);
        persistAndShow(QLatin1String("system"), QLatin1String("System"),
                       tr("You must be signed in to chat."));
        return;
    }
    const QString text = m_composer->toPlainText().trimmed();
    if (text.isEmpty()) return;

    // Transition to active layout on first message
    updateLayoutState(false);

    m_composer->clear();
    persistAndShow(QLatin1String("user"), m_username, text);

    // Auto-name session from first message
    if (m_db.init()) {
        const QString title = text.length() > 40
                                  ? text.left(37) + QLatin1String("…") : text;
        m_sessionMgr->renameSession(m_activeSessionId, title);
        emit sessionsChanged();
    }

    m_currentResponseBuffer.clear();
    m_assistantAnchor = -1;
    setUiBusy(true);
    showTypingIndicator(true);

    QStringList docIds;
    if (m_attachmentBar->hasDocument())
        docIds << m_attachmentBar->currentDocId();
    m_api.sendMessage(text, docIds);
}

void ChatWidget::attachPdf()
{
    const QString path = QFileDialog::getOpenFileName(
        this, tr("Select PDF"), QString(), tr("PDF files (*.pdf)"));
    if (path.isEmpty()) return;
    m_api.uploadPdf(path);
}

void ChatWidget::onAttachmentRemoved()
{
    persistAndShow(QLatin1String("system"), QLatin1String("System"),
                   tr("Document removed. Attach a new PDF to continue."));
}

// ── Slots — ApiClient ─────────────────────────────────────────────────────────
void ChatWidget::onToken(const QString &token)
{
    showTypingIndicator(false);
    m_currentResponseBuffer.append(token);
    updateLiveAssistantBubble();
}

void ChatWidget::onResponseFinished(const QString &fullText)
{
    showTypingIndicator(false);

    // Remove the live streaming bubble
    if (m_assistantAnchor >= 0) {
        QTextCursor c(m_historyBrowser->document());
        c.setPosition(m_assistantAnchor);
        c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
        c.removeSelectedText();
    }

    if (!m_username.isEmpty() && m_db.init() && !fullText.isEmpty())
        m_db.insertChatMessage(m_username, QLatin1String("assistant"),
                               fullText, m_activeSessionId);

    m_assistantAnchor = -1;
    m_currentResponseBuffer.clear();
    setUiBusy(false);

    appendMessage(QLatin1String("assistant"), QLatin1String("Private-AI"), fullText);
    emit sessionsChanged();
}

void ChatWidget::onApiError(const QString &message)
{
    showTypingIndicator(false);
    persistAndShow(QLatin1String("system"), QLatin1String("System"), message);
    m_assistantAnchor = -1;
    m_currentResponseBuffer.clear();
    setUiBusy(false);
}

void ChatWidget::onPdfUploadStarted(const QString &fileName)
{
    m_attachmentBar->showUploading(fileName);
    m_attachButton->setEnabled(false);
}

void ChatWidget::onPdfUploadProgress(int percent)
{
    m_attachmentBar->setProgress(percent);
}

void ChatWidget::onPdfUploaded(const QString &docId, const QString &fileName)
{
    m_attachmentBar->showReady(fileName, docId);
    m_attachButton->setEnabled(true);
    persistAndShow(QLatin1String("system"), QLatin1String("System"),
                   tr("✅ \"%1\" uploaded and indexed. You can now ask questions about it.")
                       .arg(fileName));
}

void ChatWidget::onPdfUploadFailed(const QString &message)
{
    m_attachmentBar->showError(message);
    m_attachButton->setEnabled(true);
    persistAndShow(QLatin1String("system"), QLatin1String("System"),
                   tr("⚠️ Upload failed: %1").arg(message));
}



// ── Typing indicator ──────────────────────────────────────────────────────────
void ChatWidget::showTypingIndicator(bool show)
{
    m_typingWidget->setVisible(show);
    if (show) {
        m_typingDots = 0;
        m_typingTimer->start();
    } else {
        m_typingTimer->stop();
    }
}

void ChatWidget::onTypingTick()
{
    m_typingDots = (m_typingDots + 1) % 4;
    const QString dots = QString(m_typingDots, QLatin1Char('.'));
    m_typingLabel->setText(QStringLiteral("Private-AI is typing") + dots);
}

// ── UI helpers ────────────────────────────────────────────────────────────────
void ChatWidget::setUiBusy(bool busy)
{
    m_sendButton->setEnabled(!busy);
    m_composer->setEnabled(!busy);
    m_attachButton->setEnabled(!busy);
    m_sendButton->setText(busy ? tr("…") : tr("➤"));
}

QString ChatWidget::htmlEscape(const QString &text) const
{
    return text.toHtmlEscaped().replace(QLatin1Char('\n'), QLatin1String("<br/>"));
}

QString ChatWidget::renderMarkdown(const QString &text) const
{
    return MarkdownRenderer::toHtml(text);
}

void ChatWidget::scrollToBottom()
{
    m_historyBrowser->moveCursor(QTextCursor::End);
    m_historyBrowser->ensureCursorVisible();
}

QString ChatWidget::bubbleHtml(const QString &role,
                               const QString &pill,
                               const QString &bodyHtml) const
{
    QString borderColor, bgColor, metaColor, bodyColor, outerMargin;
    if (role == QLatin1String("user")) {
        borderColor = QLatin1String("rgba(26, 86, 219, 0.85)");
        bgColor     = QLatin1String("rgba(26, 86, 219, 0.14)");
        outerMargin = QLatin1String("margin:10px 0 10px 64px;");
        metaColor   = QLatin1String("rgba(180, 210, 255, 0.88)");
        bodyColor   = QLatin1String("#e0edff");
    } else if (role == QLatin1String("assistant")) {
        borderColor = QLatin1String("rgba(59, 130, 246, 0.35)");
        bgColor     = QLatin1String("rgba(255, 255, 255, 0.03)");
        outerMargin = QLatin1String("margin:10px 68px 10px 0;");
        metaColor   = QLatin1String("rgba(180, 210, 255, 0.7)");
        bodyColor   = QLatin1String("#d0e0ff");
    } else {
        borderColor = QLatin1String("rgba(250,190,90,0.5)");
        bgColor     = QLatin1String("rgba(250,190,90,0.08)");
        outerMargin = QLatin1String("margin:10px 22px;");
        metaColor   = QLatin1String("rgba(255,225,150,0.85)");
        bodyColor   = QLatin1String("rgba(255,240,200,0.9)");
    }
    return QStringLiteral(
               "<div style='%7'>"
               "<div style='padding:11px 12px;border-radius:14px;"
               "border:1px solid rgba(30,80,200,0.12);"
               "border-left:3px solid %1;background:%2;'>"
               "<div style='font-size:11px;font-weight:750;letter-spacing:0.2px;color:%3;'>%4</div>"
               "<div style='margin-top:6px;font-size:13px;line-height:1.55;color:%5;'>%6</div>"
               "</div></div>")
        .arg(borderColor, bgColor, metaColor,
             htmlEscape(pill), bodyColor, bodyHtml, outerMargin);
}

void ChatWidget::appendMessage(const QString &role,
                               const QString &displayName,
                               const QString &plainBody)
{
    // Use markdown rendering for assistant, plain escape for others
    QString bodyHtml = (role == QLatin1String("assistant"))
                                 ? renderMarkdown(plainBody)
                                 : htmlEscape(plainBody);

    if (role == QLatin1String("assistant") && !plainBody.trimmed().isEmpty()) {
        QUrlQuery query;
        query.addQueryItem(QStringLiteral("text"), plainBody);
        QString queryStr = query.toString(QUrl::FullyEncoded);
        bodyHtml += QStringLiteral("<div style='margin-top:8px; text-align:right;'><a href='star://add?%1' style='text-decoration:none; color:#fbbf24; font-size:16px;'>★ <span style='font-size:11px; color:#637cb1;'>Save to Notes</span></a></div>")
                        .arg(queryStr);
    }

    QTextCursor c = m_historyBrowser->textCursor();
    c.movePosition(QTextCursor::End);
    c.insertHtml(bubbleHtml(role, displayName, bodyHtml));
    c.insertBlock();
    scrollToBottom();
}

void ChatWidget::persistAndShow(const QString &role,
                                const QString &displayName,
                                const QString &plainBody)
{
    if (role != QLatin1String("system")) {
        if (!m_username.isEmpty() && m_db.init())
            m_db.insertChatMessage(m_username, role, plainBody, m_activeSessionId);
    }
    appendMessage(role, displayName, plainBody);
}

void ChatWidget::updateLiveAssistantBubble()
{
    QTextCursor c(m_historyBrowser->document());
    if (m_assistantAnchor >= 0) {
        c.setPosition(m_assistantAnchor);
        c.movePosition(QTextCursor::End, QTextCursor::KeepAnchor);
        c.removeSelectedText();
    } else {
        c.movePosition(QTextCursor::End);
        m_assistantAnchor = c.position();
    }
    c.movePosition(QTextCursor::End);
    c.insertHtml(bubbleHtml(QLatin1String("assistant"),
                            QLatin1String("Private-AI"),
                            renderMarkdown(m_currentResponseBuffer)));
    c.insertBlock();
    scrollToBottom();
}

void ChatWidget::loadHistoryFromDb()
{
    if (m_username.isEmpty() || !m_db.init()) return;
    const auto rows = m_db.chatMessagesForUser(m_username, m_activeSessionId);
    m_historyBrowser->clear();
    if (rows.isEmpty()) {
        // No messages — show welcome state
        if (!m_username.isEmpty()) {
            const QString first = m_username.contains(QLatin1Char('@'))
                ? m_username.split(QLatin1Char('@')).first() : m_username;
            m_greetingLabel->setText(tr("Hi %1, what\u2019s on your mind?").arg(first));
        }
        updateLayoutState(true);
        return;
    }
    // Has messages — show active chat layout
    updateLayoutState(false);
    for (const auto &row : rows) {
        if (row.role == QLatin1String("system"))
            continue;
        QString name;
        if (row.role == QLatin1String("assistant"))   name = QLatin1String("Private-AI");
        else name = m_username;
        appendMessage(row.role, name, row.content);
    }
}


void ChatWidget::onAnchorClicked(const QUrl &link)
{
    if (link.scheme() == QLatin1String("star")) {
        if (link.path() == QLatin1String("add")) {
            QUrlQuery query(link);
            QString text = query.queryItemValue(QStringLiteral("text"));
            if (!m_username.isEmpty() && m_db.init()) {
                m_db.insertNote(m_username, text);
                emit noteAdded();
            }
        }
    }
}
