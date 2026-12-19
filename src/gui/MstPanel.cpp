// Implementation of MstPanel.h.
#include "MstPanel.h"
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

MstPanel::MstPanel(QWidget* parent) : QWidget(parent) {
    auto* prim = new QPushButton("Run Prim");
    auto* kruskal = new QPushButton("Run Kruskal");
    auto* both = new QPushButton("Compare both");
    auto* clear = new QPushButton("Clear highlight");

    table_ = new QTableWidget(0, 6);
    table_->setHorizontalHeaderLabels({"Algorithm", "Cable (m)", "Edges", "Parts", "Ops", "ms"});
    table_->horizontalHeaderItem(3)->setToolTip("Connected components, including isolated routers");
    table_->horizontalHeaderItem(4)->setToolTip(
        "Prim: adjacency scans and heap pushes, pops and decreases.\n"
        "Kruskal: link scans, sort comparisons and union attempts.");
    table_->horizontalHeaderItem(5)->setToolTip("Elapsed time for one algorithm run in milliseconds");
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);

    auto* lay = new QVBoxLayout(this);
    lay->addWidget(prim);
    lay->addWidget(kruskal);
    lay->addWidget(both);
    lay->addWidget(clear);
    lay->addWidget(table_, 1);

    connect(prim, &QPushButton::clicked, this, &MstPanel::runPrimRequested);
    connect(kruskal, &QPushButton::clicked, this, &MstPanel::runKruskalRequested);
    connect(both, &QPushButton::clicked, this, &MstPanel::compareRequested);
    connect(clear, &QPushButton::clicked, this, &MstPanel::clearHighlightRequested);
}

void MstPanel::setResult(const QString& algorithm, double lengthM, int edges, int components,
                         long long operations, double millis) {
    int row = -1;
    for (int r = 0; r < table_->rowCount(); ++r)
        if (table_->item(r, 0)->text() == algorithm) row = r;
    if (row < 0) { row = table_->rowCount(); table_->insertRow(row); }
    const QStringList cells = {algorithm, QString::number(lengthM), QString::number(edges),
                               QString::number(components), QString::number(operations),
                               QString::number(millis, 'f', 6)};
    for (int c = 0; c < cells.size(); ++c) table_->setItem(row, c, new QTableWidgetItem(cells[c]));
}

void MstPanel::clearResults() { table_->setRowCount(0); }
