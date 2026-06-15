#include "markdownrenderer.h"
#include <QRegularExpression>
#include <QStringList>

QString MarkdownRenderer::escapeHtml(const QString &text)
{
    QString out = text;
    out.replace(QLatin1Char('&'),  QLatin1String("&amp;"));
    out.replace(QLatin1Char('<'),  QLatin1String("&lt;"));
    out.replace(QLatin1Char('>'),  QLatin1String("&gt;"));
    return out;
}

QString MarkdownRenderer::processInline(const QString &text)
{
    QString out = escapeHtml(text);

    // `inline code`
    static const QRegularExpression reCode("`([^`]+)`");
    out.replace(reCode,
                QLatin1String("<code style='background:rgba(162,155,254,0.15);"
                              "border-radius:4px;padding:1px 5px;"
                              "font-family:monospace;font-size:12px;'>\\1</code>"));

    // **bold**
    static const QRegularExpression reBold("\\*\\*(.+?)\\*\\*");
    out.replace(reBold, QLatin1String("<b>\\1</b>"));

    // *italic*
    static const QRegularExpression reItalic("\\*(.+?)\\*");
    out.replace(reItalic, QLatin1String("<i>\\1</i>"));

    return out;
}

QString MarkdownRenderer::toHtml(const QString &markdown)
{
    const QStringList lines = markdown.split(QLatin1Char('\n'));
    QString html;
    html.reserve(markdown.size() * 2);

    bool inCodeBlock  = false;
    bool inBulletList = false;
    bool inNumList    = false;

    static const QRegularExpression reH1("^#\\s+(.+)");
    static const QRegularExpression reH2("^##\\s+(.+)");
    static const QRegularExpression reH3("^###\\s+(.+)");
    static const QRegularExpression reBullet("^[-*]\\s+(.+)");
    static const QRegularExpression reNum("^\\d+\\.\\s+(.+)");
    static const QRegularExpression reCodeFence("^```");

    auto closeLists = [&]() {
        if (inBulletList) { html += QLatin1String("</ul>"); inBulletList = false; }
        if (inNumList)    { html += QLatin1String("</ol>"); inNumList    = false; }
    };

    for (const QString &rawLine : lines)
    {
        const QString line = rawLine;

        // ── Code fence ───────────────────────────────────────────────────────
        if (reCodeFence.match(line).hasMatch())
        {
            if (!inCodeBlock)
            {
                closeLists();
                html += QLatin1String(
                    "<div style='background:rgba(0,0,0,0.25);"
                    "border-radius:8px;padding:10px 12px;margin:6px 0;"
                    "font-family:monospace;font-size:12px;"
                    "border-left:3px solid rgba(162,155,254,0.5);'>");
                inCodeBlock = true;
            }
            else
            {
                html += QLatin1String("</div>");
                inCodeBlock = false;
            }
            continue;
        }

        if (inCodeBlock)
        {
            html += escapeHtml(line) + QLatin1String("<br/>");
            continue;
        }

        // ── Headings ─────────────────────────────────────────────────────────
        QRegularExpressionMatch m;
        if ((m = reH3.match(line)).hasMatch()) {
            closeLists();
            html += QLatin1String("<div style='font-size:13px;font-weight:600;"
                                  "color:rgba(226,224,240,0.95);margin:10px 0 4px;'>")
                    + processInline(m.captured(1))
                    + QLatin1String("</div>");
            continue;
        }
        if ((m = reH2.match(line)).hasMatch()) {
            closeLists();
            html += QLatin1String("<div style='font-size:14px;font-weight:600;"
                                  "color:rgba(226,224,240,0.97);margin:10px 0 5px;'>")
                    + processInline(m.captured(1))
                    + QLatin1String("</div>");
            continue;
        }
        if ((m = reH1.match(line)).hasMatch()) {
            closeLists();
            html += QLatin1String("<div style='font-size:15px;font-weight:700;"
                                  "color:#fff;margin:12px 0 6px;'>")
                    + processInline(m.captured(1))
                    + QLatin1String("</div>");
            continue;
        }

        // ── Bullet list ───────────────────────────────────────────────────────
        if ((m = reBullet.match(line)).hasMatch()) {
            if (inNumList) { html += QLatin1String("</ol>"); inNumList = false; }
            if (!inBulletList) {
                html += QLatin1String(
                    "<ul style='margin:6px 0 6px 18px;padding:0;"
                    "color:rgba(235,237,246,0.90);'>");
                inBulletList = true;
            }
            html += QLatin1String("<li style='margin:2px 0;'>")
                    + processInline(m.captured(1))
                    + QLatin1String("</li>");
            continue;
        }

        // ── Numbered list ─────────────────────────────────────────────────────
        if ((m = reNum.match(line)).hasMatch()) {
            if (inBulletList) { html += QLatin1String("</ul>"); inBulletList = false; }
            if (!inNumList) {
                html += QLatin1String(
                    "<ol style='margin:6px 0 6px 18px;padding:0;"
                    "color:rgba(235,237,246,0.90);'>");
                inNumList = true;
            }
            html += QLatin1String("<li style='margin:2px 0;'>")
                    + processInline(m.captured(1))
                    + QLatin1String("</li>");
            continue;
        }

        // ── Close open lists on non-list line ─────────────────────────────────
        closeLists();

        // ── Blank line → paragraph break ──────────────────────────────────────
        if (line.trimmed().isEmpty()) {
            html += QLatin1String("<br/>");
            continue;
        }

        // ── Normal paragraph line ─────────────────────────────────────────────
        html += QLatin1String("<div style='margin:2px 0;'>")
                + processInline(line)
                + QLatin1String("</div>");
    }

    closeLists();
    if (inCodeBlock) html += QLatin1String("</div>");

    return html;
}
