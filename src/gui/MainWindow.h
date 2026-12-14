// Main window: lays out the canvas, toolbar, side panels and log, and routes their signals.
#pragma once
#include <QMainWindow>

class QLabel;
class FailurePanel;
class LogConsole;
class MstPanel;
class PacketPanel;
struct PacketRequest;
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

    // Handlers. Each one has a TODO(core) marker where NetworkService must be called.
    void onSendPacket(PacketRequest request);
    void onStep();
    void onMst(const QString& which);
    void onFailLink(int linkId);
    void onRestoreLink(int linkId);
    void onShowRoutingTable(int routerId);
    void onOpen();
    void onSave();

    // Temporary: lets you preview highlight colors without the core.
    void debugShowPath();
    void debugShowMst();
    void debugToggleLink();

    QLabel* properties_;
    TopologyView* view_;
    LogConsole* log_;
    PacketPanel* packets_;
    MstPanel* mst_;
    FailurePanel* failures_;
    QActionGroup* modeGroup_;
    bool firstShow_ = true;
    bool warnedStep_ = false;

    // TODO(core): NetworkService service_;   // add once the core classes are implemented
};
