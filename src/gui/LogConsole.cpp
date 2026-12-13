// Implementation of LogConsole.h.
#include "LogConsole.h"
#include <QContextMenuEvent>
#include <QFontDatabase>
#include <QMenu>
#include <QTime>

LogConsole::LogConsole(QWidget* parent) : QPlainTextEdit(parent) {
    setReadOnly(true);
    setMaximumBlockCount(5000);
    setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
}

void LogConsole::line(const QString& color, const QString& text) {
    const QString stamp = QTime::currentTime().toString("HH:mm:ss");
    appendHtml(QString("<span style=\"color:#888\">%1</span> <span style=\"color:%2\">%3</span>")
                   .arg(stamp, color, text.toHtmlEscaped()));
}

void LogConsole::info(const QString& t)  { line("#c8ccd4", t); }
void LogConsole::ok(const QString& t)    { line("#4cc38a", t); }
void LogConsole::warn(const QString& t)  { line("#e5b84c", t); }
void LogConsole::error(const QString& t) { line("#f0647a", t); }
void LogConsole::todo(const QString& t)  { line("#7aa2f7", "[core not connected yet] " + t); }

void LogConsole::contextMenuEvent(QContextMenuEvent* e) {
    QMenu* menu = createStandardContextMenu();
    menu->addAction("Clear log", this, &QPlainTextEdit::clear);
    menu->exec(e->globalPos());
    delete menu;
}
