// Implementation of MainWindow.h.
#include "MainWindow.h"
#include <QFileDialog>
#include <QMessageBox>
#include <QFileInfo>
#include <algorithm>
#include "model/Addressing.h"
#include <QScrollArea>
#include <QAction>
#include <QActionGroup>
#include <QApplication>
#include <QDockWidget>
#include <QGraphicsScene>
#include <QLabel>
#include "DeviceItem.h"
#include "RouterItem.h"
#include <QMenuBar>
#include <QStatusBar>
#include <QTabWidget>
#include <QToolBar>
#include "FailurePanel.h"
#include "LogConsole.h"
#include "MstPanel.h"
#include "PacketPanel.h"
#include "StatisticsPanel.h"
#include "RoutingTableDialog.h"
#include "TopologyView.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("P28 Router Simulator");
    resize(1360, 820);
    setStyleSheet(R"(
        QToolBar { background: #172b46; padding: 6px; spacing: 4px; border: none; }
        QToolBar QToolButton { color: white; padding: 7px 12px; border-radius: 5px; }
        QToolBar QToolButton:hover { background: #304967; }
        QToolBar QToolButton:checked { background: #2062cc; }
        QDockWidget::title { padding: 6px; background: palette(alternate-base); border-bottom: 1px solid #8296ad; }
        QTabBar::tab { padding: 8px 7px; }
        QPushButton[primary="true"] { background: #2062cc; color: white; border-radius: 4px; padding: 2px 8px; }
        QPushButton[primary="true"]:hover { background: #174b9c; }
        QPushButton[primary="true"]:disabled { background: #536881; color: #e1e8f1; }
        QPushButton[primary="true"]:focus { border: 2px solid #83b7ff; }
        QGroupBox { font-weight: 600; }
        QStatusBar { background: #172b46; color: white; }
        QStatusBar QLabel { color: white; }
        QTabBar::tab:selected { border-bottom: 3px solid #3984eb; }
        QPushButton, QComboBox { min-height: 28px; }
        QPlainTextEdit { background: #122035; color: #e6edf7; padding: 6px; border: none; }
    )");

    overview_ = new QLabel;
    overview_->setObjectName("networkOverview");
    overview_->setMargin(4);
    statusBar()->addPermanentWidget(overview_);
    view_ = new TopologyView(this);
    setCentralWidget(view_);

    log_ = new LogConsole(this);
    auto* logDock = new QDockWidget("Event log", this);
    logDock->setWidget(log_);
    addDockWidget(Qt::BottomDockWidgetArea, logDock);

    properties_ = new QLabel;
    properties_->setTextFormat(Qt::PlainText);
    properties_->setAlignment(Qt::AlignTop | Qt::AlignLeft);
    properties_->setMargin(10);
    properties_->setMinimumWidth(300);
    properties_->setTextInteractionFlags(Qt::TextSelectableByMouse);
    auto* propertiesDock = new QDockWidget("Properties", this);
    auto* scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setWidget(properties_);
    propertiesDock->setWidget(scroll);
    splitDockWidget(logDock, propertiesDock, Qt::Horizontal);
    resizeDocks({logDock, propertiesDock}, {640, 320}, Qt::Horizontal);

    packets_ = new PacketPanel;
    mst_ = new MstPanel;
    failures_ = new FailurePanel;
    tabs_ = new QTabWidget;
    auto* packetScroll = new QScrollArea;
    packetScroll->setFrameShape(QFrame::NoFrame);
    packetScroll->setWidgetResizable(true);
    packetScroll->setWidget(packets_);
    tabs_->addTab(packetScroll, "Packets");
    tabs_->addTab(mst_, "Cabling (MST)");
    tabs_->addTab(failures_, "Failures");
    statistics_ = new StatisticsPanel;
    tabs_->addTab(statistics_, "Statistics");
    auto* sideDock = new QDockWidget("Control panel", this);
    sideDock->setWidget(tabs_);
    addDockWidget(Qt::RightDockWidgetArea, sideDock);
    resizeDocks({sideDock}, {380}, Qt::Horizontal);
    resizeDocks({logDock}, {170}, Qt::Vertical);

    createModeToolbar();
    createMenus();
    connectSignals();
    view_->setMode(TopologyView::Mode::Select);

    view_->loadDemo();
    log_->info("Welcome! Use the toolbar to add routers, devices and links. Right-click items for more.");
    log_->info("Step advances to the next event time. Editing the topology resets traffic.");
}

void MainWindow::showEvent(QShowEvent* e) {
    QMainWindow::showEvent(e);
    if (firstShow_) {
        firstShow_ = false;
        view_->fitAll();
    }
}

// ------------------------------------------------------------------ UI building
void MainWindow::createModeToolbar() {
    auto* bar = addToolBar("Tools");
    bar->setMovable(false);
    modeGroup_ = new QActionGroup(this);
    modeGroup_->setExclusive(true);

    struct Entry { const char* text; const char* tip; const char* key; TopologyView::Mode mode; };
    const Entry entries[] = {
        {"Select",   "Select / move / delete (V)",          "V", TopologyView::Mode::Select},
        {"+ Router", "Click canvas to place a router (R)",  "R", TopologyView::Mode::AddRouter},
        {"+ PC",     "Click canvas to place a PC (P)",      "P", TopologyView::Mode::AddPC},
        {"+ Mobile", "Click canvas to place a mobile (M)",  "M", TopologyView::Mode::AddMobile},
        {"+ Server", "Click canvas to place a server (S)",  "S", TopologyView::Mode::AddServer},
        {"+ Link",   "Connect routers or change a device gateway (L)",  "L", TopologyView::Mode::AddLink},
    };
    for (const Entry& en : entries) {
        if (en.mode == TopologyView::Mode::AddRouter || en.mode == TopologyView::Mode::AddLink)
            bar->addSeparator();
        QAction* a = bar->addAction(en.text);
        a->setCheckable(true);
        a->setToolTip(en.tip);
        a->setShortcut(QKeySequence(en.key));
        a->setData(static_cast<int>(en.mode));
        modeGroup_->addAction(a);
        if (en.mode == TopologyView::Mode::Select) a->setChecked(true);
    }
    bar->addSeparator();
    auto* fit = bar->addAction("Fit", view_, &TopologyView::fitAll);
    fit->setToolTip("Fit the entire network in the window (Ctrl+0)");
    connect(modeGroup_, &QActionGroup::triggered, this, [this](QAction* a) {
        view_->setMode(static_cast<TopologyView::Mode>(a->data().toInt()));
    });
}

void MainWindow::createMenus() {
    QMenu* file = menuBar()->addMenu("&File");
    file->addAction("&Open topology...", QKeySequence::Open, this, &MainWindow::onOpen);
    file->addAction("&Save topology...", QKeySequence::Save, this, &MainWindow::onSave);
    file->addSeparator();
    file->addAction("Load packet scenario...", QKeySequence("Ctrl+Shift+O"), this, &MainWindow::onLoadPackets);
    file->addAction("Save packet scenario...", QKeySequence("Ctrl+Shift+S"), this, &MainWindow::onSavePackets);
    file->addSeparator();
    file->addAction("Load &demo topology", this, [this] { view_->loadDemo(); view_->fitAll(); });
    file->addAction("&Clear canvas", this, [this] { view_->clearAll(); log_->info("Canvas cleared."); });
    file->addSeparator();
    file->addAction("E&xit", QKeySequence::Quit, qApp, &QApplication::quit);

    QMenu* view = menuBar()->addMenu("&View");
    view->addAction("Fit to window", QKeySequence("Ctrl+0"), view_, &TopologyView::fitAll);
    view->addAction("Clear highlights", view_, &TopologyView::resetHighlights);
    view->addSeparator();
    for (QDockWidget* d : findChildren<QDockWidget*>()) view->addAction(d->toggleViewAction());

    view->addSeparator();
    view->addAction("Clear event log", QKeySequence("Ctrl+Shift+L"), log_, &LogConsole::clear);
}

void MainWindow::connectSignals() {
    connect(view_, &TopologyView::modeChanged, this, [this](TopologyView::Mode mode) {
        for (auto* action : modeGroup_->actions())
            if (action->data().toInt() == static_cast<int>(mode)) action->setChecked(true);
    });
    connect(view_, &TopologyView::logMessage, log_, &LogConsole::info);
    connect(view_, &TopologyView::statusHint, this, [this](const QString& s) { statusBar()->showMessage(s); });
    connect(view_->scene(), &QGraphicsScene::selectionChanged, this, &MainWindow::refreshProperties);
    connect(view_, &TopologyView::topologyChanged, this, &MainWindow::refreshProperties);
    connect(view_, &TopologyView::topologyChanged, this, &MainWindow::refreshPanels);
    connect(view_, &TopologyView::routingTableRequested, this, &MainWindow::onShowRoutingTable);
    connect(view_, &TopologyView::failLinkRequested, this, &MainWindow::onFailLink);
    connect(view_, &TopologyView::restoreLinkRequested, this, &MainWindow::onRestoreLink);

    connect(view_, &TopologyView::topologyChanged, this, [this](int changedLink) {
        if (changedLink != NO_ID) {
            if (!prepareNetwork(changedLink) || !linkIds_.contains(changedLink)) {
                failures_->clearReport();
                log_->error("Unable to calculate reachability for this link.");
                return;
            }
            const int id = linkIds_.value(changedLink);
            const auto& network = service_.network();
            const auto report = network.graph().link(id).up ? service_.failLink(id)
                                                            : service_.restoreLink(id);
            auto names = [&network](const auto& pairs) {
                QStringList rows;
                for (const auto& [a, b] : pairs)
                    rows.append(QString::fromStdString(network.router(a).name + " - " +
                                                       network.router(b).name));
                return rows;
            };
            failures_->setReport(names(report.lostPairs), names(report.regainedPairs));
            updateSimulation();
            return;
        }
        failures_->clearReport();
        if (!networkReady_) return;
        if (!service_.simulationIdle()) log_->warn("Topology changed. Simulation reset.");
        networkReady_ = false;
        shownEvents_ = 0;
        service_.clear();
        view_->setMotions({});
        packets_->resetPlayback();
        statistics_->setStats({});
    });
    connect(packets_, &PacketPanel::resetRequested, this, [this] {
        service_.resetSimulation();
        shownEvents_ = 0;
        view_->setMotions({});
        packets_->resetPlayback();
        statistics_->setStats({});
        log_->info("Simulation reset.");
    });
    connect(packets_, &PacketPanel::sendRequested, this, &MainWindow::onSendPacket);
    connect(packets_, &PacketPanel::playbackProgress, view_, &TopologyView::setPlaybackProgress);
    connect(packets_, &PacketPanel::stepRequested, this, &MainWindow::onStep);

    connect(mst_, &MstPanel::runPrimRequested, this, [this] { onMst("Prim"); });
    connect(mst_, &MstPanel::runKruskalRequested, this, [this] { onMst("Kruskal"); });
    connect(mst_, &MstPanel::compareRequested, this, [this] { onMst("both"); });
    connect(mst_, &MstPanel::benchmarkRequested, this, [this] {
        benchmark_.reset();
        onMst("both");
    });
    connect(mst_, &MstPanel::clearHighlightRequested, view_, &TopologyView::resetHighlights);

    connect(failures_, &FailurePanel::failRequested, this, &MainWindow::onFailLink);
    connect(failures_, &FailurePanel::restoreRequested, this, &MainWindow::onRestoreLink);
}

void MainWindow::refreshProperties() {
    const auto selected = view_->scene()->selectedItems();
    if (selected.isEmpty()) {
        properties_->setText("Select a router, device or link.");
        return;
    }
    if (selected.size() > 1) {
        properties_->setText(QString("%1 items selected").arg(selected.size()));
        return;
    }

    auto* item = selected.first();
    if (auto* link = dynamic_cast<LinkItem*>(item)) {
        const auto settings = link->settings();
        const QString state = link->state() == LinkState::Failed ? "Down" : "Up";
        const auto subnet = addressing::transit(link->id());
        properties_->setText(QString("%1 - %2  |  %3\n%4  |  %5\n%1: %6    %2: %7\n"
                                     "Length: %8  |  Bandwidth: %9 Mbps\nRouting cost: %10    Propagation: %11 ms")
            .arg(link->a()->name(), link->b()->name(), state,
                 QString::fromStdString(addressing::interfaceName(link->id())),
                 QString::fromStdString(subnet.network), QString::fromStdString(subnet.first),
                 QString::fromStdString(subnet.second))
            .arg(settings.legacyCost ? QString("N/A") : QString::number(settings.distanceM) + " m")
            .arg(settings.bandwidthMbps)
            .arg(settings.routingCost()).arg(LinkSettings::propagationMs));
    } else if (auto* router = dynamic_cast<RouterItem*>(item)) {
        QStringList lines;
        lines << QString("%1  |  Queue: %2 per outgoing link").arg(router->name()).arg(router->queueCapacity);
        lines << QString("LAN1   %1/24").arg(router->ip());
        for (auto* link : router->links()) {
            if (link->isDeviceLink()) continue;
            const auto subnet = addressing::transit(link->id());
            const bool first = link->a() == router;
            auto* peer = first ? link->b() : link->a();
            lines << QString("%1   %2/30   to %3%4")
                         .arg(QString::fromStdString(addressing::interfaceName(link->id())),
                              QString::fromStdString(first ? subnet.first : subnet.second),
                              peer->name(), link->state() == LinkState::Failed ? " (down)" : "");
        }
        properties_->setText(lines.join('\n'));
    } else if (auto* device = dynamic_cast<DeviceItem*>(item)) {
        QString type;
        switch (device->deviceType()) {
            case DeviceType::PC: type = "PC"; break;
            case DeviceType::MOBILE: type = "Mobile"; break;
            case DeviceType::SERVER: type = "Server"; break;
        }
        auto* gateway = device->gatewayLink()->b();
        properties_->setText(QString("%1  |  %2\nIP: %3/24\nGateway: %4 (%5)")
                                 .arg(device->name(), type, device->ip(), gateway->ip(), gateway->name()));
    }
}

void MainWindow::refreshPanels() {
    benchmark_.reset();
    mst_->clearResults();
    view_->clearMstHighlights();
    const TopologySnapshot s = view_->snapshot();

    const auto down = std::count_if(s.links.begin(), s.links.end(), [](const LinkData& l) { return !l.up; });
    overview_->setText(QString("Routers %1    Devices %2    Links %3    Down %4")
                           .arg(s.routers.size()).arg(s.devices.size()).arg(s.links.size()).arg(down));
    mst_->setEnabled(!s.routers.isEmpty());

    QVector<PacketPanel::DeviceRow> devs;
    for (const DeviceData& d : s.devices) devs.append({d.id, QString("%1 (%2)").arg(d.name, d.ip)});
    packets_->setDevices(devs);

    QHash<int, QString> routerName;
    for (const RouterData& r : s.routers) routerName.insert(r.id, r.name);
    QVector<FailurePanel::LinkRow> rows;
    for (const LinkData& l : s.links)
        rows.append({l.id, QString("%1 - %2  |  %3 m  |  %4 Mbps")
                               .arg(routerName.value(l.a), routerName.value(l.b))
                               .arg(l.settings.legacyCost ? QString("N/A") : QString::number(l.settings.distanceM))
                               .arg(l.settings.bandwidthMbps), l.up});
    failures_->setLinks(rows);
}

// ------------------------------------------------------------------ handlers
namespace {
struct CanvasIds {
    QVector<int> routers;
    QHash<int, int> devices;
    QHash<int, int> links;
};

bool populateNetwork(const TopologySnapshot& snapshot, NetworkService& service,
                     CanvasIds& mapping, int justChanged = NO_ID) {
    QHash<int, int> routers;
    for (const auto& router : snapshot.routers) {
        const int id = service.addRouter(router.name.toStdString(), router.ip.toStdString(),
                                          router.pos.x(), router.pos.y());
        if (id == NO_ID || !service.setQueueCapacity(id, router.queueCapacity)) return false;
        routers.insert(router.id, id);
        mapping.routers.append(router.id);
    }
    for (const auto& device : snapshot.devices) {
        const int id = service.addDevice(device.name.toStdString(), device.ip.toStdString(),
            device.type, routers.value(device.gatewayRouter, NO_ID), device.pos.x(), device.pos.y());
        if (id == NO_ID) return false;
        mapping.devices.insert(device.id, id);
    }
    for (const auto& link : snapshot.links) {
        // A first click can precede service initialization. Reconstruct the pre-click state.
        const bool up = link.id == justChanged ? !link.up : link.up;
        const int id = service.addLink(routers.value(link.a, NO_ID), routers.value(link.b, NO_ID),
                                        link.settings, up);
        if (id == NO_ID) return false;
        mapping.links.insert(link.id, id);
    }
    return true;
}
} // namespace

bool MainWindow::prepareNetwork(int justChanged) {
    if (networkReady_) return true;
    service_.clear();
    CanvasIds mapping;
    if (!populateNetwork(view_->snapshot(), service_, mapping, justChanged)) return false;
    canvasRouters_ = std::move(mapping.routers);
    deviceIds_ = std::move(mapping.devices);
    linkIds_ = std::move(mapping.links);
    networkReady_ = true;
    return true;
}

void MainWindow::updateSimulation() {
    packets_->setStats(service_.stats());
    statistics_->setStats(service_.stats());
    packets_->setNextDelay(service_.nextDelayMs());
    auto motions = service_.motions();
    for (auto& motion : motions) {
        motion.from = canvasRouters_.at(motion.from);
        motion.to = canvasRouters_.at(motion.to);
    }
    view_->setMotions(std::move(motions));
    const auto& events = service_.log().all();
    // Bound rendering work for large simultaneous bursts.
    const auto end = std::min(events.size(), shownEvents_ + 50);
    for (; shownEvents_ < end; ++shownEvents_) {
        const auto& event = events[shownEvents_];
        log_->info(QString("[%1 ms] %2").arg(event.timeMs, 0, 'f', 6)
                       .arg(QString::fromStdString(event.text)));
    }
    if (shownEvents_ < events.size()) {
        log_->info(QString("%1 additional events at this step.").arg(events.size() - shownEvents_));
        shownEvents_ = events.size();
    }
}

void MainWindow::onSendPacket(PacketRequest request) {
    if (!prepareNetwork()) {
        log_->error("Unable to build the simulation network.");
        return;
    }
    request.source = deviceIds_.value(request.source, NO_ID);
    request.destination = deviceIds_.value(request.destination, NO_ID);
    if (service_.sendPackets(request) == NO_ID) {
        log_->warn("Check the two endpoints and remaining packet capacity.");
        return;
    }
    log_->info(QString("Scheduled %1 packet(s). Use Step or Play.").arg(request.count));
    updateSimulation();
}

void MainWindow::onStep() {
    service_.step();
    updateSimulation();
}

void MainWindow::onMst(const QString& which) {
    const auto snapshot = view_->snapshot();
    if (snapshot.routers.isEmpty() || !prepareNetwork()) {
        log_->warn("Add a valid router network before planning cabling.");
        return;
    }

    auto showRow = [this](const QString& algorithm, const MstResult& result) {
        mst_->setResult(algorithm, result.totalCost, static_cast<int>(result.linkIds.size()),
                        result.componentCount, result.operations, result.millis);
    };
    // Measure both on the same snapshot. Switching highlights reuses the measured pair.
    if (!benchmark_) benchmark_ = service_.runMstComparison();
    const auto& comparison = *benchmark_;
    const auto& plan = which == "Kruskal" ? comparison.kruskal : comparison.prim;
    if (which == "both") {
        showRow("Prim", comparison.prim);
        showRow("Kruskal", comparison.kruskal);
        if (!comparison.sameTotalCost ||
            comparison.prim.componentCount != comparison.kruskal.componentCount) {
            view_->clearMstHighlights();
            log_->error("Cabling results disagree. Check the comparison table.");
            return;
        }
        log_->ok("Both algorithms agree on cable length. Showing Prim's links.");
    } else {
        showRow(which, plan);
    }

    mst_->showPlan(which == "Kruskal" ? "Kruskal" : "Prim", plan.componentCount);
    QVector<int> selected;
    for (int id : plan.linkIds) selected.append(snapshot.links.at(id).id);
    view_->resetHighlights();
    view_->highlightLinks(selected, LinkState::Mst);
    if (plan.componentCount > 1)
        log_->warn(QString("Disconnected network: showing a forest with %1 components.")
                       .arg(plan.componentCount));
}

void MainWindow::onFailLink(int linkId) { view_->setLinkState(linkId, LinkState::Failed); }
void MainWindow::onRestoreLink(int linkId) { view_->setLinkState(linkId, LinkState::Normal); }

void MainWindow::onShowRoutingTable(int routerId) {
    const auto snapshot = view_->snapshot();
    QHash<int, int> indices;
    std::vector<std::string> gateways;
    std::vector<NetworkService::TransitLink> links;
    for (const auto& router : snapshot.routers) {
        indices.insert(router.id, static_cast<int>(gateways.size()));
        gateways.push_back(router.ip.toStdString());
    }
    if (!indices.contains(routerId)) return;
    const int source = indices.value(routerId);
    for (const auto& link : snapshot.links)
        links.push_back({link.id, indices.value(link.a), indices.value(link.b),
                         link.settings.routingCost(), link.up});

    QVector<RoutingTableDialog::Row> rows;
    for (const auto& route : NetworkService::prefixRoutes(source, gateways, links)) {
        rows.append({QString::fromStdString(route.destination), QString::fromStdString(route.nextHop),
                     QString::fromStdString(route.outgoing),
                     route.cost == INF_COST ? "-" : QString::number(route.cost, 'g', 9)});
    }
    RoutingTableDialog dlg(this);
    dlg.setContent(snapshot.routers[source].name, rows,
                   "LAN destinations and directly connected transit networks. Costs use active links.");
    dlg.exec();
}

void MainWindow::onLoadPackets() {
    if (view_->snapshot().devices.size() < 2 || !prepareNetwork()) {
        QMessageBox::warning(this, "Load packet scenario", "Open a network with at least two devices first.");
        return;
    }
    packets_->stopPlaying();
    const auto path = QFileDialog::getOpenFileName(this, "Load packet scenario", "data",
                                                    "Packet scenarios (*.txt);;All files (*)");
    if (path.isEmpty()) return;
    const int before = service_.stats().active();
    std::string error;
    if (!service_.loadPacketFile(path.toStdString(), error)) {
        QMessageBox::warning(this, "Cannot load packet scenario", QString::fromStdString(error));
        return;
    }
    updateSimulation();
    tabs_->setCurrentIndex(0);
    log_->info(QString("Scheduled %1 packets from %2. Use Step or Play.")
                   .arg(service_.stats().active() - before).arg(QFileInfo(path).fileName()));
}

void MainWindow::onSavePackets() {
    if (!service_.hasPacketBatch()) {
        QMessageBox::information(this, "Save packet scenario",
            "Send or load packets first. Requests made before the next step are saved together.");
        return;
    }
    QFileDialog dialog(this, "Save latest packet batch", "data", "Packet scenarios (*.txt)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("txt");
    if (dialog.exec() != QDialog::Accepted) return;
    const auto path = dialog.selectedFiles().first();
    std::string error;
    if (!service_.savePacketFile(path.toStdString(), error)) {
        QMessageBox::warning(this, "Cannot save packet scenario", QString::fromStdString(error));
        return;
    }
    log_->ok("Saved latest packet batch to " + QFileInfo(path).fileName());
}

void MainWindow::onOpen() {
    const auto path = QFileDialog::getOpenFileName(this, "Open topology", "data",
                                                   "Topology files (*.txt);;All files (*)");
    if (path.isEmpty()) return;
    NetworkService loaded;
    std::string error;
    if (!loaded.loadFile(path.toStdString(), error)) {
        QMessageBox::warning(this, "Cannot open topology", QString::fromStdString(error));
        return;
    }
    view_->loadNetwork(loaded.network());
    log_->ok("Opened " + QFileInfo(path).fileName());
}

void MainWindow::onSave() {
    QFileDialog dialog(this, "Save topology", "data", "Topology files (*.txt)");
    dialog.setAcceptMode(QFileDialog::AcceptSave);
    dialog.setDefaultSuffix("txt");
    if (dialog.exec() != QDialog::Accepted) return;
    const auto path = dialog.selectedFiles().first();

    // Positions may have changed since the last run. Leave active packets and queues alone.
    NetworkService saved;
    CanvasIds mapping;
    std::string error;
    if (!populateNetwork(view_->snapshot(), saved, mapping)) {
        QMessageBox::warning(this, "Cannot save topology", "Check the current nodes and links.");
        return;
    }
    if (!saved.saveFile(path.toStdString(), error)) {
        QMessageBox::warning(this, "Cannot save topology", QString::fromStdString(error));
        return;
    }
    log_->ok("Saved " + QFileInfo(path).fileName());
}
