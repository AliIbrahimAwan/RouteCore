// Implementation of RoutingTableDialog.h.
#include "RoutingTableDialog.h"
#include <QHeaderView>
#include <QLabel>
#include <QTableWidget>
#include <QVBoxLayout>

RoutingTableDialog::RoutingTableDialog(QWidget* parent) : QDialog(parent) {
    resize(810, 480);
    title_ = new QLabel;
    note_ = new QLabel;
    note_->setWordWrap(true);
    table_ = new QTableWidget(0, 4);
    table_->setHorizontalHeaderLabels({"Destination network", "Next hop", "Outgoing interface", "Routing cost"});
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);

    auto* lay = new QVBoxLayout(this);
    lay->addWidget(title_);
    lay->addWidget(table_, 1);
    lay->addWidget(note_);
}

void RoutingTableDialog::setContent(const QString& routerName, const QVector<Row>& rows,
                                    const QString& note) {
    setWindowTitle("Routing table - " + routerName);
    title_->setText("<b>Routing table of " + routerName.toHtmlEscaped() + "</b>");
    note_->setText(note);
    table_->setRowCount(rows.size());
    for (int i = 0; i < rows.size(); ++i) {
        table_->setItem(i, 0, new QTableWidgetItem(rows[i].destination));
        table_->setItem(i, 1, new QTableWidgetItem(rows[i].nextHop));
        table_->setItem(i, 2, new QTableWidgetItem(rows[i].outgoing));
        table_->setItem(i, 3, new QTableWidgetItem(rows[i].totalCost));
    }
}
