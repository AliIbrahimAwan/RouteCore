// Panel listing links (fail/restore) and the router pairs that lost or regained connectivity.
#pragma once
#include <QVector>
#include <QWidget>

class QLabel;
class QListWidget;
class QPushButton;

class FailurePanel : public QWidget {
    Q_OBJECT
public:
    struct LinkRow { int id; QString text; bool up; };

    explicit FailurePanel(QWidget* parent = nullptr);

    void setLinks(const QVector<LinkRow>& rows);              // keeps the selection if possible
    void clearReport();
    void setReport(const QStringList& lost, const QStringList& regained);

signals:
    void failRequested(int linkId);
    void restoreRequested(int linkId);

private:
    void updateButtons();

    QListWidget* links_;
    QLabel* summary_;
    QListWidget* report_;
    QPushButton* fail_;
    QPushButton* restore_;
};
