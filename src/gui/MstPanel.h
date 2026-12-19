// Panel to run Prim, Kruskal or both and show the comparison table.
#pragma once
#include <QWidget>

class QTableWidget;

class MstPanel : public QWidget {
    Q_OBJECT
public:
    explicit MstPanel(QWidget* parent = nullptr);

    // Adds or replaces the row of `algorithm` ("Prim" / "Kruskal").
    void setResult(const QString& algorithm, double lengthM, int edges, int components,
                   long long operations, double millis);
    void clearResults();

signals:
    void runPrimRequested();
    void runKruskalRequested();
    void compareRequested();
    void clearHighlightRequested();

private:
    QTableWidget* table_;
};
