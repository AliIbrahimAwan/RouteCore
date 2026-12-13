// Read-only console that prints every simulation event (colored by kind).
#pragma once
#include <QPlainTextEdit>

class LogConsole : public QPlainTextEdit {
    Q_OBJECT
public:
    explicit LogConsole(QWidget* parent = nullptr);

    void info(const QString& text);
    void ok(const QString& text);
    void warn(const QString& text);
    void error(const QString& text);
    void todo(const QString& text);     // "core not connected yet" notes

protected:
    void contextMenuEvent(QContextMenuEvent* e) override;

private:
    void line(const QString& color, const QString& text);
};
