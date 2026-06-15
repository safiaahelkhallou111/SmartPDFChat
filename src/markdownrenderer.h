#pragma once
#include <QString>

// ─────────────────────────────────────────────────────────────────────────────
//  MarkdownRenderer
//  Lightweight markdown → HTML converter for QTextBrowser.
//  Supports: **bold**, *italic*, `code`, ```blocks```,
//            # headings, - bullet lists, numbered lists, blank lines.
// ─────────────────────────────────────────────────────────────────────────────
class MarkdownRenderer
{
public:
    // Convert a plain markdown string to HTML safe for QTextBrowser
    static QString toHtml(const QString &markdown);

private:
    static QString escapeHtml(const QString &text);
    static QString processInline(const QString &text);
};
