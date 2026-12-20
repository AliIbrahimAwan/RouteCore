// Implementation of MstPanel.h.
#include "MstPanel.h"
#include <QHeaderView>
#include <QLabel>
#include <QHBoxLayout>
#include <QPushButton>
#include <QTableWidget>
#include <QVBoxLayout>

MstPanel::MstPanel(QWidget* parent) : QWidget(parent) {
    auto* prim = new QPushButton("Run Prim");
    auto* kruskal = new QPushButton("Run Kruskal");
    auto* both = new QPushButton("Compare both");
    auto* clear = new QPushButton("Clear highlight");

    both->setProperty("primary", true);
    benchmark_ = new QPushButton("Benchmark again");
    benchmark_->setToolTip("Measure both algorithms again and replace the displayed times.");
    summary_ = new QLabel;
    summary_->setWordWrap(true);
    summary_->setObjectName("planSummary");
    table_ = new QTableWidget(0, 6);
    table_->setHorizontalHeaderLabels({"Algorithm", "Cable (m)", "Edges", "Parts", "Ops", "ms"});
    table_->horizontalHeaderItem(3)->setToolTip("Connected components, including isolated routers");
    table_->horizontalHeaderItem(4)->setToolTip(
        "Prim: adjacency scans and heap pushes, pops and decreases.\n"
        "Kruskal: link scans, sort comparisons and union attempts.");
    table_->horizontalHeaderItem(5)->setToolTip("Elapsed time for one algorithm run in milliseconds");
    table_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    table_->horizontalHeader()->setStretchLastSection(true);
    table_->verticalHeader()->hide();
    table_->setAlternatingRowColors(true);
    table_->setMinimumHeight(116);
    table_->setMaximumHeight(150);
    table_->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table_->setSelectionBehavior(QAbstractItemView::SelectRows);

    auto* lay = new QVBoxLayout(this);
    auto* runs = new QHBoxLayout;
    runs->addWidget(prim);
    runs->addWidget(kruskal);
    lay->addLayout(runs);
    lay->addWidget(both);
    lay->addWidget(summary_);
    lay->addWidget(table_);
    auto* note = new QLabel("Times are measured once per topology. Use Benchmark again for fresh timings.");
    note->setWordWrap(true);
    lay->addWidget(note);
    auto* actions = new QHBoxLayout;
    actions->addWidget(benchmark_);
    actions->addWidget(clear);
    lay->addLayout(actions);
    lay->addStretch();
    clearResults();
    connect(benchmark_, &QPushButton::clicked, this, &MstPanel::benchmarkRequested);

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

void MstPanel::showPlan(const QString& algorithm, int components) {
    benchmark_->setEnabled(true);
    summary_->setText(components == 1 ? algorithm + " · Minimum spanning tree"
                                     : QString("%1 · Forest with %2 components").arg(algorithm).arg(components));
}

void MstPanel::clearResults() {
    table_->setRowCount(0);
    benchmark_->setEnabled(false);
    summary_->setText("Choose an algorithm to plan cabling.");
}
