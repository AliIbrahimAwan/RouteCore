// Dialog showing the routing table of a chosen router (QTableWidget).
#pragma once
#include <QDialog>
#include <QVector>

class QLabel;
class QTableWidget;

class RoutingTableDialog : public QDialog {
    Q_OBJECT
public:
    struct Row { QString destination; QString nextHop; QString outgoing; QString totalCost; };

    explicit RoutingTableDialog(QWidget* parent = nullptr);

    // `note` is shown under the table (e.g. "core not connected yet").
    void setContent(const QString& routerName, const QVector<Row>& rows, const QString& note);

private:
    QLabel* title_;
    QLabel* note_;
    QTableWidget* table_;
};
