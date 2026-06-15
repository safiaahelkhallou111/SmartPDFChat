#include "mainwindow.h"

#include "chatwidget.h"
#include <QInputDialog>
#include "dashboardwidget.h"
#include "sidebarwidget.h"
#include "noteswidget.h"
#include "databasemanager.h"

#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QLabel>
#include <QStackedWidget>
#include <QWidget>
#include <QPushButton>
#include <QParallelAnimationGroup>
#include <QPropertyAnimation>

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
{
    setWindowTitle(tr("SmartPDF | AI Study Assistant"));
    setMinimumSize(960, 640);
    resize(1200, 760);

    m_db = new DatabaseManager(this);

    // ── Central widget: sidebar + stacked content ─────────────────────────────
    auto *central = new QWidget(this);
    central->setObjectName(QStringLiteral("mainRoot"));
    setCentralWidget(central);

    auto *layout = new QHBoxLayout(central);
    layout->setContentsMargins(0, 0, 0, 0);
    layout->setSpacing(0);

    // Sidebar
    m_sidebar = new SidebarWidget(central);
    layout->addWidget(m_sidebar);

    // Right Container (Top Header Bar + Stacked Pages)
    auto *rightContainer = new QWidget(central);
    rightContainer->setObjectName(QStringLiteral("rightContainer"));
    auto *rightLayout = new QVBoxLayout(rightContainer);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(0);

    // Top Header Bar
    auto *headerWidget = new QWidget(rightContainer);
    headerWidget->setObjectName(QStringLiteral("topHeaderBar"));
    headerWidget->setFixedHeight(44);
    headerWidget->setAttribute(Qt::WA_StyledBackground, true);

    auto *headerLayout = new QHBoxLayout(headerWidget);
    headerLayout->setContentsMargins(16, 8, 16, 0);
    headerLayout->setSpacing(0);

    auto *toggleBtn = new QPushButton(QStringLiteral("☰"), headerWidget);
    toggleBtn->setObjectName(QStringLiteral("sidebarToggleBtn"));
    toggleBtn->setCursor(Qt::PointingHandCursor);
    toggleBtn->setFixedSize(28, 28);

    headerLayout->addWidget(toggleBtn);
    headerLayout->addStretch();

    rightLayout->addWidget(headerWidget);

    // Stacked pages
    m_stack = new QStackedWidget(rightContainer);
    m_stack->setObjectName(QStringLiteral("contentStack"));
    rightLayout->addWidget(m_stack, 1);

    layout->addWidget(rightContainer, 1);

    // ── Pages ─────────────────────────────────────────────────────────────────
    // 0 — Dashboard
    m_dashboard = new DashboardWidget(rightContainer);
    m_stack->addWidget(m_dashboard);

    // 1 — Chat
    m_chat = new ChatWidget(rightContainer);
    m_stack->addWidget(m_chat);

    // 2..N — Placeholder pages for Phase 3 features
    // Summary
    auto *summaryPage = new QLabel(tr("Summary panel — coming in Phase 3"), m_stack);
    summaryPage->setAlignment(Qt::AlignCenter);
    summaryPage->setObjectName(QStringLiteral("placeholderPage"));
    m_stack->addWidget(summaryPage);

    // Notes
    m_notes = new NotesWidget(m_db, rightContainer);
    m_stack->addWidget(m_notes);

    // Start on dashboard
    m_stack->setCurrentIndex(0);
    m_sidebar->setActivePage(QStringLiteral("dashboard"));

    // ── Sidebar animation group ────────────────────────────────────────────────
    m_sidebarGroup = new QParallelAnimationGroup(this);

    auto *animMin = new QPropertyAnimation(m_sidebar, "minimumWidth", this);
    auto *animMax = new QPropertyAnimation(m_sidebar, "maximumWidth", this);

    animMin->setDuration(250);
    animMin->setEasingCurve(QEasingCurve::OutCubic);
    animMax->setDuration(250);
    animMax->setEasingCurve(QEasingCurve::OutCubic);

    m_sidebarGroup->addAnimation(animMin);
    m_sidebarGroup->addAnimation(animMax);

    // ── Connections ───────────────────────────────────────────────────────────
    connect(m_sidebar,   &SidebarWidget::navRequested,        this, &MainWindow::onNavRequested);
    connect(m_sidebar,   &SidebarWidget::newSessionRequested,   this, &MainWindow::onNewSession);
    connect(m_dashboard, &DashboardWidget::actionRequested,   this, &MainWindow::onDashboardAction);
    connect(toggleBtn,   &QPushButton::clicked,                 this, &MainWindow::toggleSidebar);

    // Connect sessionSelected to switch to chat and load clicked session
    connect(m_sidebar, &SidebarWidget::sessionSelected, this, [this](const QString &sid) {
        navigateTo(QStringLiteral("chat"));
        m_chat->loadSession(sid);
    });

    // Connect session deletion
    connect(m_sidebar, &SidebarWidget::sessionDeleteRequested, this, &MainWindow::onDeleteSession);

    // Connect session rename
    connect(m_sidebar, &SidebarWidget::sessionRenameRequested, this, &MainWindow::onRenameSession);

    // Connect Chat's noteAdded to Notes' loadNotes
    connect(m_chat, &ChatWidget::noteAdded, m_notes, &NotesWidget::loadNotes);
    
    // Connect Chat's sessionsChanged to MainWindow's refreshSidebarSessions
    connect(m_chat, &ChatWidget::sessionsChanged, this, &MainWindow::refreshSidebarSessions);

    // Connect Chat's backToDashboardRequested to go back to the dashboard
    connect(m_chat, &ChatWidget::backToDashboardRequested, this, [this]() {
        navigateTo(QStringLiteral("dashboard"));
    });
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::setUser(const QString &username)
{
    m_username = username.trimmed();
    m_sidebar->setUser(m_username);
    m_dashboard->setUser(m_username);
    m_chat->setUsername(m_username);
    m_notes->setUsername(m_username);

    // Refresh stats from DB
    if (m_db->init()) {
        int sessionCount = m_db->sessionsForUser(m_username).size();
        int messageCount = m_db->chatMessagesForUser(m_username).size();
        int notesCount = m_db->notesForUser(m_username).size();
        m_dashboard->setStats(messageCount, notesCount, sessionCount);
    } else {
        m_dashboard->setStats(0, 0, 0);
    }

    refreshSidebarSessions();
}

// ─────────────────────────────────────────────────────────────────────────────
void MainWindow::onNavRequested(const QString &page)
{
    navigateTo(page);
}

void MainWindow::onDashboardAction(const QString &action)
{
    if (action == QLatin1String("new_chat") ||
        action == QLatin1String("upload_pdf"))
    {
        onNewSession();
    }
    else
    {
        navigateTo(action);
    }
}

void MainWindow::onNewSession()
{
    m_chat->newSession();
    navigateTo(QStringLiteral("chat"));
}

void MainWindow::navigateTo(const QString &page)
{
    m_sidebar->setActivePage(page);

    if (page == QLatin1String("chat")) {
        m_stack->setCurrentIndex(1);
    } else if (page == QLatin1String("summary")) {
        m_stack->setCurrentIndex(2);
    } else if (page == QLatin1String("notes")) {
        m_notes->loadNotes();
        m_stack->setCurrentIndex(3);
    } else {
        // dashboard
        if (m_db->init()) {
            int sessionCount = m_db->sessionsForUser(m_username).size();
            int messageCount = m_db->chatMessagesForUser(m_username).size();
            int notesCount = m_db->notesForUser(m_username).size();
            m_dashboard->setStats(messageCount, notesCount, sessionCount);
        }
        m_stack->setCurrentIndex(0);
    }
}

void MainWindow::toggleSidebar()
{
    bool currentlyCollapsed = (m_sidebar->maximumWidth() == 0);

    m_sidebarGroup->stop();

    int startWidth = m_sidebar->width();
    int endWidth = currentlyCollapsed ? 240 : 0;

    if (currentlyCollapsed) {
        m_sidebar->setVisible(true);
    }

    auto *animMin = qobject_cast<QPropertyAnimation*>(m_sidebarGroup->animationAt(0));
    auto *animMax = qobject_cast<QPropertyAnimation*>(m_sidebarGroup->animationAt(1));

    animMin->setStartValue(startWidth);
    animMin->setEndValue(endWidth);

    animMax->setStartValue(startWidth);
    animMax->setEndValue(endWidth);

    connect(m_sidebarGroup, &QParallelAnimationGroup::finished, this, [this, endWidth]() {
        if (endWidth == 0) {
            m_sidebar->setVisible(false);
        }
        m_sidebarGroup->disconnect();
    });

    m_sidebarGroup->start();
}

void MainWindow::refreshSidebarSessions()
{
    m_sidebar->clearSessions();
    if (m_username.isEmpty() || !m_db->init()) return;
    auto sessions = m_db->sessionsForUser(m_username);
    for (const auto &s : sessions) {
        m_sidebar->addSession(s.title, s.id);
    }
}

void MainWindow::onDeleteSession(const QString &sessionId)
{
    if (m_username.isEmpty() || !m_db->init()) return;

    m_db->deleteSession(m_username, sessionId);

    if (m_chat->activeSessionId() == sessionId) {
        auto sessions = m_db->sessionsForUser(m_username);
        if (!sessions.isEmpty()) {
            m_chat->loadSession(sessions.first().id);
        } else {
            m_chat->newSession();
        }
    }

    refreshSidebarSessions();
}

void MainWindow::onRenameSession(const QString &sessionId, const QString &currentTitle)
{
    if (m_username.isEmpty() || !m_db->init()) return;

    bool ok = false;
    QString newTitle = QInputDialog::getText(this,
                                             tr("Rename Chat"),
                                             tr("Enter new name for this chat:"),
                                             QLineEdit::Normal,
                                             currentTitle,
                                             &ok);
    if (ok && !newTitle.trimmed().isEmpty()) {
        m_db->renameSession(sessionId, newTitle.trimmed());
        refreshSidebarSessions();
    }
}
