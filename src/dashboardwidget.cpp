#include "dashboardwidget.h"

#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>
#include <QPropertyAnimation>
#include <QShowEvent>
#include <QPixmap>
#include <QPainter>
#include <QSvgRenderer>

DashboardWidget::DashboardWidget(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("dashboardRoot"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto *scroll = new QScrollArea(this);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setStyleSheet(QStringLiteral("background:transparent;"));

    auto *content = new QWidget();
    content->setObjectName(QStringLiteral("dashboardRoot"));
    content->setAttribute(Qt::WA_StyledBackground, true);

    // Two-column layout: left column contains stats and options, right contains robot image
    auto *mainHLayout = new QHBoxLayout(content);
    mainHLayout->setContentsMargins(0, 0, 0, 0);
    mainHLayout->setSpacing(0);

    auto *leftCol = new QWidget(content);
    leftCol->setObjectName(QStringLiteral("dashboardLeftCol"));
    leftCol->setAttribute(Qt::WA_StyledBackground, true);
    auto *root = new QVBoxLayout(leftCol);
    root->setContentsMargins(0, 0, 0, 40);
    root->setSpacing(0);

    // ── Hero ──────────────────────────────────────────────────────────────────
    auto *hero = new QWidget(leftCol);
    auto *heroLay = new QVBoxLayout(hero);
    heroLay->setContentsMargins(48, 48, 48, 28);
    heroLay->setSpacing(6);

    m_greetingLabel = new QLabel(tr("Welcome back"), leftCol);
    m_greetingLabel->setObjectName(QStringLiteral("dashboardGreeting"));

    m_subLabel = new QLabel(tr("What would you like to study today?"), leftCol);
    m_subLabel->setObjectName(QStringLiteral("dashboardSubGreeting"));

    heroLay->addWidget(m_greetingLabel);
    heroLay->addWidget(m_subLabel);
    root->addWidget(hero);

    // ── Quick actions grid ────────────────────────────────────────────────────
    auto *actionsSection = new QLabel(tr("QUICK ACTIONS"), leftCol);
    actionsSection->setObjectName(QStringLiteral("dashboardSectionTitle"));
    root->addWidget(actionsSection);

    auto *actionsRow = new QWidget(leftCol);
    auto *actionsLay = new QHBoxLayout(actionsRow);
    actionsLay->setContentsMargins(48, 0, 48, 28);
    actionsLay->setSpacing(12);

    actionsLay->addWidget(makeActionCard(QStringLiteral("✦"),
                                         tr("New Chat"),    tr("Start a conversation\nabout your document"),  QStringLiteral("new_chat")));
    actionsLay->addWidget(makeActionCard(QStringLiteral("▤"),
                                         tr("Upload PDF"),  tr("Index a new document\nfor AI analysis"),       QStringLiteral("upload_pdf")));

    root->addWidget(actionsRow);

    // ── Stats ─────────────────────────────────────────────────────────────────
    auto *statsSection = new QLabel(tr("YOUR PROGRESS"), leftCol);
    statsSection->setObjectName(QStringLiteral("dashboardSectionTitle"));
    root->addWidget(statsSection);

    auto *statsRow = new QWidget(leftCol);
    auto *statsLay = new QHBoxLayout(statsRow);
    statsLay->setContentsMargins(48, 0, 48, 28);
    statsLay->setSpacing(12);

    statsLay->addWidget(makeStatCard(&m_statMessages, tr("Total messages")));
    statsLay->addWidget(makeStatCard(&m_statPdfs,     tr("PDFs indexed")));
    statsLay->addWidget(makeStatCard(&m_statSessions, tr("Sessions")));
    statsLay->addStretch();

    root->addWidget(statsRow);

    // ── Recent documents ──────────────────────────────────────────────────────
    auto *recentSection = new QLabel(tr("RECENT DOCUMENTS"), leftCol);
    recentSection->setObjectName(QStringLiteral("dashboardSectionTitle"));
    root->addWidget(recentSection);

    m_recentContainer = new QWidget(leftCol);
    auto *recentLay = new QVBoxLayout(m_recentContainer);
    recentLay->setContentsMargins(48, 0, 48, 0);
    recentLay->setSpacing(0);
    root->addWidget(m_recentContainer);

    root->addStretch();

    // ── Right Column (Robot Illustration) ──────────────────────────────────────
    auto *rightCol = new QWidget(content);
    rightCol->setObjectName(QStringLiteral("dashboardRightCol"));
    rightCol->setAttribute(Qt::WA_StyledBackground, true);
    auto *rightLay = new QVBoxLayout(rightCol);
    rightLay->setContentsMargins(0, 40, 48, 0);
    rightLay->setSpacing(0);
    rightLay->setAlignment(Qt::AlignCenter);

    auto *robotContainer = new QWidget(rightCol);
    robotContainer->setFixedSize(260, 380);

    m_robotLabel = new QLabel(robotContainer);
    m_robotLabel->setObjectName(QStringLiteral("dashboardRobotLabel"));
    m_robotLabel->setScaledContents(true);
    m_robotLabel->setAttribute(Qt::WA_TranslucentBackground, true);
    QPixmap robotPx(QStringLiteral(":/assets/chatbot.png"));
    if (!robotPx.isNull()) {
        robotPx = robotPx.scaled(260, 320, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    }
    m_robotLabel->setPixmap(robotPx);
    m_robotLabel->setGeometry(0, 20, 260, 320);
    m_robotLabel->installEventFilter(this);

    rightLay->addWidget(robotContainer);
    rightLay->addStretch();

    mainHLayout->addWidget(leftCol, 3);
    mainHLayout->addWidget(rightCol, 1);

    scroll->setWidget(content);

    auto *outerLay = new QVBoxLayout(this);
    outerLay->setContentsMargins(0, 0, 0, 0);
    outerLay->addWidget(scroll);
}

// ─────────────────────────────────────────────────────────────────────────────
void DashboardWidget::setUser(const QString &username)
{
    const QString firstName = username.contains(QLatin1Char('@'))
    ? username.split(QLatin1Char('@')).first()
    : username;
    m_greetingLabel->setText(tr("Welcome back, %1!").arg(firstName));
}

void DashboardWidget::setStats(int messagesTotal, int pdfsIndexed, int sessionCount)
{
    m_statMessages->setText(QString::number(messagesTotal));
    m_statPdfs->setText(QString::number(pdfsIndexed));
    m_statSessions->setText(QString::number(sessionCount));
}

void DashboardWidget::addRecentDocument(const QString &name, const QString &date)
{
    addRecentItem(name, date);
}

void DashboardWidget::clearRecentDocuments()
{
    QLayout *lay = m_recentContainer->layout();
    while (lay->count())
    {
        QLayoutItem *item = lay->takeAt(0);
        if (item->widget()) item->widget()->deleteLater();
        delete item;
    }
}

// ─────────────────────────────────────────────────────────────────────────────
//  Private helpers
// ─────────────────────────────────────────────────────────────────────────────
QWidget *DashboardWidget::makeActionCard(const QString &icon,
                                         const QString &title,
                                         const QString &desc,
                                         const QString &action)
{
    auto *card = new QPushButton(this);
    card->setObjectName(QStringLiteral("quickActionCard"));
    card->setCursor(Qt::PointingHandCursor);
    card->setAttribute(Qt::WA_StyledBackground, true);
    card->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    card->setMinimumHeight(110);

    // Use a layout inside the button via a child widget trick
    auto *inner = new QWidget(card);
    inner->setAttribute(Qt::WA_TransparentForMouseEvents, true);
    auto *lay = new QVBoxLayout(inner);
    lay->setContentsMargins(20, 20, 20, 20);
    lay->setSpacing(4);

    auto *iconLabel = new QLabel(icon, inner);
    iconLabel->setObjectName(QStringLiteral("quickActionIcon"));

    auto *titleLabel = new QLabel(title, inner);
    titleLabel->setObjectName(QStringLiteral("quickActionTitle"));

    auto *descLabel = new QLabel(desc, inner);
    descLabel->setObjectName(QStringLiteral("quickActionDesc"));
    descLabel->setWordWrap(true);

    lay->addWidget(iconLabel);
    lay->addWidget(titleLabel);
    lay->addWidget(descLabel);
    lay->addStretch();

    auto *outerLay = new QVBoxLayout(card);
    outerLay->setContentsMargins(0, 0, 0, 0);
    outerLay->addWidget(inner);

    const QString act = action;
    connect(card, &QPushButton::clicked, this, [this, act]() {
        emit actionRequested(act);
    });

    return card;
}

QWidget *DashboardWidget::makeStatCard(QLabel **valueOut, const QString &label)
{
    auto *card = new QWidget(this);
    card->setObjectName(QStringLiteral("statCard"));
    card->setAttribute(Qt::WA_StyledBackground, true);
    card->setMinimumWidth(120);

    auto *lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 16, 18, 16);
    lay->setSpacing(4);

    auto *valueLabel = new QLabel(QStringLiteral("0"), card);
    valueLabel->setObjectName(QStringLiteral("statValue"));

    auto *textLabel = new QLabel(label, card);
    textLabel->setObjectName(QStringLiteral("statLabel"));

    lay->addWidget(valueLabel);
    lay->addWidget(textLabel);

    *valueOut = valueLabel;
    return card;
}

void DashboardWidget::addRecentItem(const QString &name, const QString &date)
{
    auto *item = new QWidget(m_recentContainer);
    item->setObjectName(QStringLiteral("recentDocItem"));
    item->setAttribute(Qt::WA_StyledBackground, true);
    item->setCursor(Qt::PointingHandCursor);

    auto *lay = new QVBoxLayout(item);
    lay->setContentsMargins(16, 12, 16, 12);
    lay->setSpacing(2);

    auto *nameLabel = new QLabel(QStringLiteral("▤  ") + name, item);
    nameLabel->setObjectName(QStringLiteral("recentDocName"));

    auto *metaLabel = new QLabel(date, item);
    metaLabel->setObjectName(QStringLiteral("recentDocMeta"));

    lay->addWidget(nameLabel);
    lay->addWidget(metaLabel);

    m_recentContainer->layout()->addWidget(item);
}

void DashboardWidget::showEvent(QShowEvent *event)
{
    QWidget::showEvent(event);
    if (!m_robotAnim && m_robotLabel) {
        m_robotAnim = new QPropertyAnimation(m_robotLabel, "pos", this);
        m_robotAnim->setDuration(3000);
        m_robotAnim->setLoopCount(-1);
        m_robotAnim->setEasingCurve(QEasingCurve::InOutSine);
        m_robotAnim->setKeyValueAt(0.0, QPoint(0, 20));
        m_robotAnim->setKeyValueAt(0.5, QPoint(0, 5));
        m_robotAnim->setKeyValueAt(1.0, QPoint(0, 20));
        m_robotAnim->start();
    }
}

bool DashboardWidget::eventFilter(QObject *watched, QEvent *event)
{
    if (watched == m_robotLabel) {
        if (event->type() == QEvent::Enter) {
            m_isHovered = true;
            if (m_robotAnim) {
                m_robotAnim->stop();
            }
            if (m_hoverAnim) {
                m_hoverAnim->stop();
                delete m_hoverAnim;
            }
            m_hoverAnim = new QPropertyAnimation(m_robotLabel, "pos", this);
            m_hoverAnim->setDuration(400);
            m_hoverAnim->setEasingCurve(QEasingCurve::OutBack);
            m_hoverAnim->setStartValue(m_robotLabel->pos());
            m_hoverAnim->setEndValue(QPoint(0, -10)); // Playful jump up
            m_hoverAnim->start();
        }
        else if (event->type() == QEvent::Leave) {
            m_isHovered = false;
            if (m_hoverAnim) {
                m_hoverAnim->stop();
                delete m_hoverAnim;
            }
            m_hoverAnim = new QPropertyAnimation(m_robotLabel, "pos", this);
            m_hoverAnim->setDuration(300);
            m_hoverAnim->setEasingCurve(QEasingCurve::OutQuad);
            m_hoverAnim->setStartValue(m_robotLabel->pos());
            m_hoverAnim->setEndValue(QPoint(0, 20));
            connect(m_hoverAnim, &QPropertyAnimation::finished, this, [this]() {
                if (!m_isHovered && m_robotAnim) {
                    m_robotAnim->start();
                }
            });
            m_hoverAnim->start();
        }
    }
    return QWidget::eventFilter(watched, event);
}
