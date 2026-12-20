// Panel to run Prim, Kruskal or both and show the comparison table.
#pragma once
#include <QWidget>

class QLabel;
class QPushButton;
class QTableWidget;

class MstPanel : public QWidget {
    Q_OBJECT
public:
    explicit MstPanel(QWidget* parent = nullptr);

    // Adds or replaces the row of `algorithm` ("Prim" / "Kruskal").
    void setResult(const QString& algorithm, double lengthM, int edges, int components,
                   long long operations, double millis);
    void clearResults();
    void showPlan(const QString& algorithm, int components);

signals:
    void runPrimRequested();
    void runKruskalRequested();
    void compareRequested();
    void benchmarkRequested();
    void clearHighlightRequested();

private:
    QLabel* summary_;
    QPushButton* benchmark_;
    QTableWidget* table_;
};
