// Main window: lays out the canvas, toolbar, side panels and log, and routes their signals.
#pragma once
#include <QMainWindow>
#include <QHash>
#include <optional>
#include "NetworkService.h"

class QLabel;
class QTabWidget;
class FailurePanel;
class LogConsole;
class MstPanel;
class PacketPanel;
class StatisticsPanel;
class QActionGroup;
class TopologyView;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

protected:
    void showEvent(QShowEvent* e) override;

private:
    void createModeToolbar();
    void createMenus();
    void connectSignals();
    void refreshProperties();
    void refreshPanels();                 // rebuilds device/link lists from the canvas

    bool prepareNetwork(int justChanged = NO_ID);
    void updateSimulation();
    void onSendPacket(PacketRequest request);
    void onStep();
    void onMst(const QString& which);
    void onFailLink(int linkId);
    void onRestoreLink(int linkId);
    void onShowRoutingTable(int routerId);
    void onOpen();
    void onSave();
    void onLoadPackets();
    void onSavePackets();

    std::optional<MstComparison> benchmark_;
    QLabel* overview_;
    QTabWidget* tabs_;
    QLabel* properties_;
    TopologyView* view_;
    LogConsole* log_;
    PacketPanel* packets_;
    StatisticsPanel* statistics_;
    MstPanel* mst_;
    FailurePanel* failures_;
    QActionGroup* modeGroup_;
    bool firstShow_ = true;
    NetworkService service_;
    bool networkReady_ = false;
    QVector<int> canvasRouters_;
    QHash<int, int> deviceIds_;
    QHash<int, int> linkIds_;
    std::size_t shownEvents_ = 0;
};
