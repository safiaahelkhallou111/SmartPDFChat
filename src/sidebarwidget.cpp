#include "sidebarwidget.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStyle>
#include <QVBoxLayout>

SidebarWidget::SidebarWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("sidebar"));
    setAttribute(Qt::WA_StyledBackground, true);
    setFixedWidth(240);

    auto *root = new QVBoxLayout(this);
    root->setContentsMargins(0, 0, 0, 0);
    root->setSpacing(0);

    // ── Brand ─────────────────────────────────────────────────────────────────
    auto *brand = new QWidget(this);
    brand->setObjectName(QStringLiteral("sidebarBrand"));
    brand->setAttribute(Qt::WA_StyledBackground, true);

    auto *brandLay = new QVBoxLayout(brand);
    brandLay->setContentsMargins(20, 20, 20, 16);
    brandLay->setSpacing(2);

    auto *appName = new QLabel(QStringLiteral("SmartPDF"), brand);
    appName->setObjectName(QStringLiteral("sidebarAppName"));

    auto *appSub = new QLabel(QStringLiteral("AI Study Assistant"), brand);
    appSub->setObjectName(QStringLiteral("sidebarAppSub"));

    brandLay->addWidget(appName);
    brandLay->addWidget(appSub);
    root->addWidget(brand);

    // ── Main navigation ───────────────────────────────────────────────────────
    auto *newBtn = new QPushButton(QStringLiteral("+  ") + tr("New chat"), this);
    newBtn->setObjectName(QStringLiteral("sidebarNewBtn"));
    newBtn->setCursor(Qt::PointingHandCursor);
    connect(newBtn, &QPushButton::clicked, this, &SidebarWidget::newSessionRequested);
    root->addWidget(newBtn);

    root->addWidget(makeNavButton(QStringLiteral("☰"), tr("Notes"),      QStringLiteral("notes")));

    // ── Sessions ──────────────────────────────────────────────────────────────
    auto *sessSection = new QLabel(tr("RECENT CHATS"), this);
    sessSection->setObjectName(QStringLiteral("sidebarSectionLabel"));
    root->addWidget(sessSection);

    // Scrollable session list
    m_sessionArea = new QWidget(this);
    m_sessionList = new QVBoxLayout(m_sessionArea);
    m_sessionList->setContentsMargins(0, 4, 0, 4);
    m_sessionList->setSpacing(1);
    m_sessionList->addStretch();

    auto *scroll = new QScrollArea(this);
    scroll->setWidget(m_sessionArea);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("background:transparent;"));
    root->addWidget(scroll, 1);

    // ── User area ─────────────────────────────────────────────────────────────
    auto *userBar = new QWidget(this);
    userBar->setObjectName(QStringLiteral("sidebarUser"));
    userBar->setAttribute(Qt::WA_StyledBackground, true);

    auto *userLay = new QHBoxLayout(userBar);
    userLay->setContentsMargins(16, 14, 16, 14);
    userLay->setSpacing(10);

    m_avatarLabel = new QLabel(QStringLiteral("?"), userBar);
    m_avatarLabel->setObjectName(QStringLiteral("avatarCircle"));
    m_avatarLabel->setAlignment(Qt::AlignCenter);
    m_avatarLabel->setAttribute(Qt::WA_StyledBackground, true);
    m_avatarLabel->setFixedSize(36, 36);

    auto *nameCol = new QVBoxLayout();
    nameCol->setSpacing(2);
    m_usernameLabel = new QLabel(QStringLiteral("—"), userBar);
    m_usernameLabel->setObjectName(QStringLiteral("sidebarUsername"));

    m_userSubLabel = new QLabel(tr("Student"), userBar);
    m_userSubLabel->setObjectName(QStringLiteral("sidebarUserSub"));

    nameCol->addWidget(m_usernameLabel);
    nameCol->addWidget(m_userSubLabel);

    userLay->addWidget(m_avatarLabel);
    userLay->addLayout(nameCol, 1);
    root->addWidget(userBar);
}

// ─────────────────────────────────────────────────────────────────────────────
void SidebarWidget::setUser(const QString &username)
{
    m_avatarLabel->setText(initials(username));
    // Truncate long emails for display
    QString display = username;
    if (display.length() > 20)
        display = display.left(17) + QStringLiteral("…");
    m_usernameLabel->setText(display);
}

void SidebarWidget::setActivePage(const QString &page)
{
    m_activePage = page;
    updateNavStyles();
}

void SidebarWidget::addSession(const QString &title, const QString &sessionId)
{
    // Container widget for the session row
    auto *row = new QWidget(m_sessionArea);
    row->setObjectName(QStringLiteral("sessionRow"));
    row->setAttribute(Qt::WA_StyledBackground, true);

    auto *lay = new QHBoxLayout(row);
    lay->setContentsMargins(8, 2, 8, 2);
    lay->setSpacing(4);

    // Select button
    auto *btn = new QPushButton(title, row);
    btn->setObjectName(QStringLiteral("sessionItem"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setToolTip(title);
    btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Preferred);

    const QString id = sessionId;
    connect(btn, &QPushButton::clicked, this, [this, id]() {
        emit sessionSelected(id);
    });

    // Rename button
    auto *renBtn = new QPushButton(QStringLiteral("✎"), row);
    renBtn->setObjectName(QStringLiteral("sessionRenameBtn"));
    renBtn->setCursor(Qt::PointingHandCursor);
    renBtn->setFixedSize(20, 20);
    renBtn->setToolTip(tr("Rename Chat"));

    connect(renBtn, &QPushButton::clicked, this, [this, id, title]() {
        emit sessionRenameRequested(id, title);
    });

    // Delete button
    auto *delBtn = new QPushButton(QStringLiteral("✕"), row);
    delBtn->setObjectName(QStringLiteral("sessionDeleteBtn"));
    delBtn->setCursor(Qt::PointingHandCursor);
    delBtn->setFixedSize(20, 20);
    delBtn->setToolTip(tr("Delete Chat"));

    connect(delBtn, &QPushButton::clicked, this, [this, id]() {
        emit sessionDeleteRequested(id);
    });

    lay->addWidget(btn, 1);
    lay->addWidget(renBtn);
    lay->addWidget(delBtn);

    // Insert before the trailing stretch (last item)
    int insertPos = m_sessionList->count() - 1;
    m_sessionList->insertWidget(insertPos, row);
}

void SidebarWidget::clearSessions()
{
    // Remove all widgets except the stretch at the end
    while (m_sessionList->count() > 1)
    {
        QLayoutItem *item = m_sessionList->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
QPushButton *SidebarWidget::makeNavButton(const QString &icon,
                                          const QString &label,
                                          const QString &page)
{
    auto *btn = new QPushButton(icon + QStringLiteral("  ") + label, this);
    btn->setObjectName(QStringLiteral("sidebarNavBtn"));
    btn->setCursor(Qt::PointingHandCursor);
    btn->setProperty("page", page);

    const QString p = page;
    connect(btn, &QPushButton::clicked, this, [this, p]() {
        emit navRequested(p);
    });

    m_navButtons.append(btn);
    return btn;
}

void SidebarWidget::updateNavStyles()
{
    for (QPushButton *btn : m_navButtons)
    {
        const bool active = (btn->property("page").toString() == m_activePage);
        btn->setProperty("active", active ? QStringLiteral("true") : QStringLiteral("false"));
        btn->style()->unpolish(btn);
        btn->style()->polish(btn);
    }
}

QString SidebarWidget::initials(const QString &username) const
{
    if (username.isEmpty()) return QStringLiteral("?");
    // For emails take first char before @
    const QString base = username.contains(QLatin1Char('@'))
                             ? username.split(QLatin1Char('@')).first()
                             : username;
    return base.left(2).toUpper();
}
