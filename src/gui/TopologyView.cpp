// Implementation of TopologyView.h.
#include "TopologyView.h"
#include <QContextMenuEvent>
#include <QActionGroup>
#include <QGraphicsScene>
#include <QInputDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QLabel>
#include <QSpinBox>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <QtMath>
#include "DeviceItem.h"
#include "RouterItem.h"
#include "model/Addressing.h"
#include "model/Network.h"
#include <QSignalBlocker>
#include <QSet>

TopologyView::TopologyView(QWidget* parent) : QGraphicsView(parent), scene_(new QGraphicsScene(this)) {
    scene_->setSceneRect(-1500, -1000, 3000, 2000);
    setScene(scene_);
    setRenderHint(QPainter::Antialiasing);
    setTransformationAnchor(QGraphicsView::AnchorUnderMouse);
    setViewportUpdateMode(QGraphicsView::FullViewportUpdate);
    setFocusPolicy(Qt::StrongFocus);
    setMode(Mode::Select);
}

// ------------------------------------------------------------------ modes
void TopologyView::setMode(Mode m) {
    cancelPending();
    mode_ = m;
    emit modeChanged(m);
    setDragMode(m == Mode::Select ? QGraphicsView::RubberBandDrag : QGraphicsView::NoDrag);
    viewport()->setCursor(m == Mode::Select ? Qt::ArrowCursor : Qt::CrossCursor);
    switch (m) {
        case Mode::Select:    emit statusHint("Select: drag nodes, double-click a link to configure it, right-click for more, Del deletes"); break;
        case Mode::AddRouter: emit statusHint("Click on empty space to place a router"); break;
        case Mode::AddPC:     emit statusHint("Click to place a PC (connects to the nearest router)"); break;
        case Mode::AddMobile: emit statusHint("Click to place a mobile (connects to the nearest router)"); break;
        case Mode::AddServer: emit statusHint("Click to place a server (connects to the nearest router)"); break;
        case Mode::AddLink:   emit statusHint("Select two routers, or a device and its new gateway (Esc cancels)"); break;
    }
}

void TopologyView::cancelPending() {
    if (pendingLinkStart_) pendingLinkStart_->setHighlighted(false);
    pendingLinkStart_ = nullptr;
}

QPointF TopologyView::snap(QPointF p) {
    return QPointF(qRound(p.x() / 10.0) * 10.0, qRound(p.y() / 10.0) * 10.0);
}

// ------------------------------------------------------------------ building
bool TopologyView::identityAvailable(const QString& name, const QString& ip) const {
    for (auto* router : routers_)
        if (router->name() == name || (!ip.isNull() && router->ip() == ip)) return false;
    for (auto* device : devices_)
        if (device->name() == name || (!ip.isNull() && device->ip() == ip)) return false;
    return true;
}

int TopologyView::addRouter(const QString& name, const QString& ip, QPointF pos) {
    if (!addressing::validGateway(ip.toStdString())) return -1;
    if (name.isEmpty() || ip.isEmpty() || !identityAvailable(name, ip)) return -1;
    const int id = nextRouterId_++;
    auto* item = new RouterItem(id, name, ip);
    item->setPos(pos);
    scene_->addItem(item);
    routers_.insert(id, item);
    emit topologyChanged();
    return id;
}

int TopologyView::addRouter(QPointF pos) {
    int number = nextRouterId_ + 1;
    while (!identityAvailable(QString("R%1").arg(number), {})) ++number;
    const QString name = QString("R%1").arg(number);
    for (int n = 1; n <= 256; ++n) {
        const QString ip = QString("192.168.%1.1").arg(n % 256);
        if (identityAvailable(name, ip)) return addRouter(name, ip, snap(pos));
    }
    emit logMessage("All 256 LAN subnets are in use.");
    return -1;
}

QString TopologyView::availableIp(int gateway) const {
    const auto prefix = routers_.value(gateway)->ip().section('.', 0, 2) + ".";
    QSet<QString> used;
    for (auto* device : devices_)
        if (device->gatewayRouter() == gateway) used.insert(device->ip());
    for (int host = 10; host <= 254; ++host) {
        const auto candidate = prefix + QString::number(host);
        if (!used.contains(candidate)) return candidate;
    }
    return {};
}

void TopologyView::changeGateway(DeviceItem* device, RouterItem* router) {
    if (device->gatewayRouter() == router->id()) return;
    const QString ip = availableIp(router->id());
    if (ip.isEmpty()) {
        emit logMessage(QString("No free addresses on %1. Gateway unchanged.").arg(router->name()));
        return;
    }
    device->setIp(ip);
    attachDevice(device, router);
    emit topologyChanged();
    emit logMessage(QString("%1 now uses %2 with IP %3.").arg(device->name(), router->name(), ip));
}

void TopologyView::attachDevice(DeviceItem* device, RouterItem* router) {
    if (auto* old = device->gatewayLink()) {
        old->detach();
        delete old;
    }
    auto* cable = new LinkItem(-1, device, router, {}, true);
    scene_->addItem(cable);
    device->setGateway(router->id(), cable);
    device->setToolTip(QString("%1\nGateway: %2").arg(device->ip(), router->name()));
}

int TopologyView::addDevice(const QString& name, const QString& ip, DeviceType type,
                            int gatewayRouter, QPointF pos) {
    RouterItem* gw = routers_.value(gatewayRouter, nullptr);
    if (!gw || name.isEmpty() || ip.isEmpty() || !identityAvailable(name, ip)) return -1;
    if (!addressing::validDevice(ip.toStdString(), gw->ip().toStdString())) return -1;
    const int id = nextDeviceId_++;
    auto* item = new DeviceItem(id, name, ip, type, gatewayRouter);
    item->setPos(pos);
    scene_->addItem(item);
    attachDevice(item, gw);
    devices_.insert(id, item);
    emit topologyChanged();
    return id;
}

int TopologyView::addDevice(DeviceType type, int gatewayRouter, QPointF pos) {
    if (!routers_.contains(gatewayRouter)) return -1;
    int& count = deviceCounters_[static_cast<int>(type)];
    QString prefix = "PC";
    if (type == DeviceType::MOBILE) prefix = "Phone";
    if (type == DeviceType::SERVER) prefix = "Server";
    QString name;
    do {
        name = prefix + QString::number(++count);
    } while (!identityAvailable(name, QString()));
    const QString ip = availableIp(gatewayRouter);
    if (!ip.isEmpty()) return addDevice(name, ip, type, gatewayRouter, snap(pos));
    emit logMessage("No free device addresses for this gateway.");
    return -1;
}

int TopologyView::addLink(int a, int b, LinkSettings settings) {
    if (!settings.valid()) return -1;
    if (a == b || !routers_.contains(a) || !routers_.contains(b) || findLink(a, b)) return -1;
    if (nextLinkId_ >= addressing::transitCapacity) {
        emit logMessage("Transit address pool exhausted.");
        return -1;
    }
    const int id = nextLinkId_++;
    auto* link = new LinkItem(id, routers_[a], routers_[b], settings, false);
    scene_->addItem(link);
    links_.insert(id, link);
    emit topologyChanged();
    return id;
}

LinkItem* TopologyView::findLink(int a, int b) const {
    for (LinkItem* l : links_) {
        const int x = l->a()->id(), y = l->b()->id();
        if ((x == a && y == b) || (x == b && y == a)) return l;
    }
    return nullptr;
}

int TopologyView::nearestRouter(QPointF pos) const {
    int best = -1;
    qreal bestDist = 1e18;
    for (auto it = routers_.begin(); it != routers_.end(); ++it) {
        const qreal d = QLineF(it.value()->scenePos(), pos).length();
        if (d < bestDist) { bestDist = d; best = it.key(); }
    }
    return best;
}

// ------------------------------------------------------------------ removing
void TopologyView::removeLink(int id) {
    LinkItem* l = links_.take(id);
    if (!l) return;
    l->detach();
    scene_->removeItem(l);
    delete l;
    emit topologyChanged();
}

void TopologyView::removeDevice(int id) {
    DeviceItem* d = devices_.take(id);
    if (!d) return;
    if (pendingLinkStart_ == d) cancelPending();
    if (LinkItem* cable = d->gatewayLink()) {
        cable->detach();
        scene_->removeItem(cable);
        delete cable;
    }
    scene_->removeItem(d);
    delete d;
    emit topologyChanged();
}

void TopologyView::removeRouter(int id) {
    RouterItem* r = routers_.value(id, nullptr);
    if (!r) return;
    if (pendingLinkStart_ == r) pendingLinkStart_ = nullptr;
    QVector<int> linkIds, deviceIds;
    for (auto it = links_.begin(); it != links_.end(); ++it)
        if (it.value()->a() == r || it.value()->b() == r) linkIds.append(it.key());
    for (auto it = devices_.begin(); it != devices_.end(); ++it)
        if (it.value()->gatewayRouter() == id) deviceIds.append(it.key());
    for (int l : linkIds) removeLink(l);
    for (int d : deviceIds) removeDevice(d);
    routers_.remove(id);
    scene_->removeItem(r);
    delete r;
    emit topologyChanged();
}

void TopologyView::deleteSelected() {
    QVector<int> rs, ds, ls;
    for (QGraphicsItem* it : scene_->selectedItems()) {
        if (auto* r = dynamic_cast<RouterItem*>(it)) rs.append(r->id());
        else if (auto* d = dynamic_cast<DeviceItem*>(it)) ds.append(d->id());
        else if (auto* l = dynamic_cast<LinkItem*>(it)) { if (!l->isDeviceLink()) ls.append(l->id()); }
    }
    for (int l : ls) removeLink(l);
    for (int d : ds) removeDevice(d);
    for (int r : rs) removeRouter(r);
}

void TopologyView::clearAll() {
    cancelPending();
    scene_->clearSelection();
    routers_.clear();
    devices_.clear();
    links_.clear();
    scene_->clear();        // deletes every item
    nextRouterId_ = nextDeviceId_ = nextLinkId_ = 0;
    deviceCounters_.clear();
    emit topologyCleared();
    emit topologyChanged();
}

void TopologyView::loadNetwork(const Network& network) {
    setMode(Mode::Select);
    {
        // Rebuild once, without exposing intermediate topology edits or failure events.
        QSignalBlocker block(this);
        clearAll();
        for (const auto& router : network.routers()) {
            const int id = addRouter(QString::fromStdString(router.name), QString::fromStdString(router.ip),
                                     {router.x, router.y});
            routers_[id]->queueCapacity = router.queueCapacity;
        }
        for (const auto& device : network.devices())
            addDevice(QString::fromStdString(device.name), QString::fromStdString(device.ip),
                      device.type, device.gatewayRouter, {device.x, device.y});
        for (const auto& link : network.graph().links()) {
            auto settings = link.settings.value_or(LinkSettings{});
            if (!link.settings) settings.legacyCost = link.cost;
            const int id = addLink(link.a, link.b, settings);
            if (!link.up) links_[id]->setState(LinkState::Failed);
        }
        scene_->setSceneRect(QRectF(-1500, -1000, 3000, 2000).united(
            scene_->itemsBoundingRect().adjusted(-100, -100, 100, 100)));
    }
    emit topologyCleared();
    emit topologyChanged();
    fitAll();
}

void TopologyView::loadDemo() {
    clearAll();
    const int r1 = addRouter("R1", "192.168.1.1", {100, 100});
    const int r2 = addRouter("R2", "192.168.2.1", {320, 100});
    const int r3 = addRouter("R3", "192.168.3.1", {100, 300});
    const int r4 = addRouter("R4", "192.168.4.1", {320, 300});
    const int r5 = addRouter("R5", "192.168.5.1", {540, 200});
    addDevice("PC1", "192.168.1.10", DeviceType::PC, r1, {20, 20});
    addDevice("Phone1", "192.168.2.20", DeviceType::MOBILE, r2, {400, 20});
    addDevice("Server1", "192.168.5.30", DeviceType::SERVER, r5, {640, 300});
    addDevice("PC2", "192.168.3.11", DeviceType::PC, r3, {20, 400});
    addLink(r1, r2, {200, 2500});
    addLink(r1, r3, {100, 5000});
    addLink(r2, r3, {50, 10000});
    addLink(r2, r4, {250, 2000});
    addLink(r3, r4, {400, 1250});
    addLink(r4, r5, {150, 1000});
    emit logMessage("Demo topology loaded (5 routers, 4 devices, 6 links).");
}

TopologySnapshot TopologyView::snapshot() const {
    TopologySnapshot s;
    for (auto* r : routers_) s.routers.append({r->id(), r->name(), r->ip(), r->scenePos(), r->queueCapacity});
    for (auto* d : devices_)
        s.devices.append({d->id(), d->name(), d->ip(), d->deviceType(), d->gatewayRouter(), d->scenePos()});
    for (auto* l : links_)
        s.links.append({l->id(), l->a()->id(), l->b()->id(), l->settings(), l->state() != LinkState::Failed});
    return s;
}

// ------------------------------------------------------------------ visual states
void TopologyView::setLinkState(int linkId, LinkState state) {
    if (LinkItem* l = links_.value(linkId, nullptr)) {
        const bool wasDown = l->state() == LinkState::Failed;
        l->setState(state);
        if (wasDown != (state == LinkState::Failed)) emit topologyChanged(linkId);
    }
}

void TopologyView::highlightLinks(const QVector<int>& linkIds, LinkState state) {
    for (int id : linkIds)
        if (LinkItem* l = links_.value(id, nullptr))
            if (l->state() != LinkState::Failed) l->setState(state);
}

void TopologyView::highlightPath(const QVector<int>& ids) {
    resetHighlights();
    for (int i = 0; i < ids.size(); ++i) {
        if (RouterItem* r = routers_.value(ids[i], nullptr)) r->setHighlighted(true);
        if (i + 1 < ids.size())
            if (LinkItem* l = findLink(ids[i], ids[i + 1]))
                if (l->state() != LinkState::Failed) l->setState(LinkState::Path);
    }
}

void TopologyView::clearMstHighlights() {
    for (auto* link : links_)
        if (link->state() == LinkState::Mst) link->setState(LinkState::Normal);
}

void TopologyView::resetHighlights() {
    for (auto* r : routers_) r->setHighlighted(false);
    for (auto* d : devices_) d->setHighlighted(false);
    for (auto* l : links_)
        if (l->state() == LinkState::Path || l->state() == LinkState::Mst) l->setState(LinkState::Normal);
}

void TopologyView::fitAll() {
    if (scene_->items().isEmpty()) { resetTransform(); return; }
    fitInView(scene_->itemsBoundingRect().adjusted(-60, -60, 60, 60), Qt::KeepAspectRatio);
    if (transform().m11() > 1.5) { resetTransform(); scale(1.5, 1.5); }
}

// ------------------------------------------------------------------ mouse / keyboard
void TopologyView::mousePressEvent(QMouseEvent* e) {
    if (e->button() == Qt::LeftButton && mode_ != Mode::Select) {
        const QPointF p = mapToScene(e->pos());
        handleModeClick(p, scene_->itemAt(p, transform()));
        e->accept();
        return;
    }
    QGraphicsView::mousePressEvent(e);
}

void TopologyView::handleModeClick(QPointF p, QGraphicsItem* hit) {
    switch (mode_) {
        case Mode::Select:
            break;
        case Mode::AddRouter:
            if (!hit) {
                const int id = addRouter(p);
                if (id >= 0) emit logMessage(QString("Added router %1.").arg(routers_[id]->name()));
            }
            break;
        case Mode::AddPC:
        case Mode::AddMobile:
        case Mode::AddServer: {
            if (hit) break;
            const int gw = nearestRouter(p);
            if (gw < 0) { emit logMessage("Add a router first: devices need a gateway router."); break; }
            const DeviceType t = mode_ == Mode::AddPC ? DeviceType::PC
                               : mode_ == Mode::AddMobile ? DeviceType::MOBILE : DeviceType::SERVER;
            const int id = addDevice(t, gw, p);
            if (id >= 0) emit logMessage(QString("Added %1 (gateway %2).")
                                             .arg(devices_[id]->name(), routers_[gw]->name()));
            break;
        }
        case Mode::AddLink: {
            auto* node = dynamic_cast<NodeItem*>(hit);
            if (!node) break;
            if (!pendingLinkStart_) {
                pendingLinkStart_ = node;
                node->setHighlighted(true);
                emit statusHint("Choose the other endpoint (Esc cancels)");
                break;
            }
            NodeItem* first = pendingLinkStart_;
            setMode(Mode::AddLink);
            if (first == node) break;
            auto* a = dynamic_cast<RouterItem*>(first);
            auto* b = dynamic_cast<RouterItem*>(node);
            if (a && b) {
                if (findLink(a->id(), b->id())) emit logMessage("These routers are already linked.");
                else configureLink(a, b);
            } else if (a || b) {
                auto* device = dynamic_cast<DeviceItem*>(a ? node : first);
                changeGateway(device, a ? a : b);
            } else {
                emit logMessage("Choose a router as the device gateway.");
            }
            break;
        }
    }
}

void TopologyView::mouseDoubleClickEvent(QMouseEvent* e) {
    if (mode_ == Mode::Select) {
        if (auto* l = dynamic_cast<LinkItem*>(scene_->itemAt(mapToScene(e->pos()), transform())))
            if (!l->isDeviceLink()) { configureLink(l->a(), l->b(), l); return; }
    }
    QGraphicsView::mouseDoubleClickEvent(e);
}

void TopologyView::configureLink(NodeItem* a, NodeItem* b, LinkItem* existing) {
    const LinkSettings initial = existing ? existing->settings() : LinkSettings{};
    QDialog dialog(this);
    dialog.setWindowTitle(QString("Link %1 - %2").arg(a->name(), b->name()));
    QFormLayout form(&dialog);
    QSpinBox distance, bandwidth;
    distance.setRange(1, LinkSettings::maxDistanceM);
    distance.setValue(initial.distanceM);
    bandwidth.setRange(1, LinkSettings::referenceMbps);
    bandwidth.setValue(initial.bandwidthMbps);
    QLabel cost;
    auto updateCost = [&] {
        const LinkSettings settings{distance.value(), bandwidth.value()};
        cost.setText(QString::number(settings.routingCost()));
    };
    connect(&bandwidth, &QSpinBox::valueChanged, &dialog, updateCost);
    updateCost();
    if (initial.legacyCost)
        form.addRow(new QLabel(QString("Legacy cost %1. OK switches to physical settings.")
                                 .arg(*initial.legacyCost)));
    form.addRow("Cable length (m)", &distance);
    form.addRow(QString("Bandwidth (1-%1 Mbps)").arg(LinkSettings::referenceMbps), &bandwidth);
    form.addRow("Routing cost", &cost);
    form.addRow("Fixed propagation", new QLabel(QString("%1 ms").arg(LinkSettings::propagationMs)));
    QDialogButtonBox buttons(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    form.addRow(&buttons);
    connect(&buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(&buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;

    const LinkSettings settings{distance.value(), bandwidth.value()};
    if (existing) {
        // Confirming a legacy link intentionally converts it to physical settings.
        if (!initial.legacyCost && initial.distanceM == settings.distanceM &&
            initial.bandwidthMbps == settings.bandwidthMbps) return;
        existing->setSettings(settings);
        emit topologyChanged();
    } else if (addLink(a->id(), b->id(), settings) < 0) {
        return;
    }
    emit logMessage(QString("%1 - %2: %3 m, %4 Mbps, routing cost %5.")
                        .arg(a->name(), b->name()).arg(settings.distanceM)
                        .arg(settings.bandwidthMbps).arg(settings.routingCost()));
}

void TopologyView::keyPressEvent(QKeyEvent* e) {
    if (e->key() == Qt::Key_Escape) {
        cancelPending();
        setMode(Mode::Select);
        emit statusHint("Select mode");
        return;
    }
    if (e->key() == Qt::Key_Delete || e->key() == Qt::Key_Backspace) {
        deleteSelected();
        return;
    }
    QGraphicsView::keyPressEvent(e);
}

void TopologyView::wheelEvent(QWheelEvent* e) {
    const int delta = e->angleDelta().y();
    if (!delta) return;
    const qreal factor = delta > 0 ? 1.15 : 1.0 / 1.15;
    const qreal next = transform().m11() * factor;
    // Fit can shrink a large topology below the manual zoom-out limit.
    if ((delta < 0 && next < 0.3) || (delta > 0 && next > 3.0)) return;
    scale(factor, factor);
}

void TopologyView::contextMenuEvent(QContextMenuEvent* e) {
    cancelPending();
    QGraphicsItem* hit = scene_->itemAt(mapToScene(e->pos()), transform());
    QMenu menu(this);

    if (auto* r = dynamic_cast<RouterItem*>(hit)) {
        const int id = r->id();
        menu.addAction("Queue capacity...", [this, r] {
            bool ok = false;
            const int capacity = QInputDialog::getInt(this, r->name(),
                "Waiting packets per outgoing link", r->queueCapacity, 1, 10000, 1, &ok);
            if (!ok || capacity == r->queueCapacity) return;
            r->queueCapacity = capacity;
            emit topologyChanged();
            emit logMessage(QString("%1: queue capacity %2 per outgoing link.").arg(r->name()).arg(capacity));
        });
        menu.addAction("Show routing table", [this, id] { emit routingTableRequested(id); });
        menu.addAction("Delete router " + r->name(), [this, id] { removeRouter(id); });
    } else if (auto* d = dynamic_cast<DeviceItem*>(hit)) {
        const int id = d->id();
        auto* gateways = menu.addMenu("Gateway router");
        auto* choices = new QActionGroup(gateways);
        for (auto* router : routers_) {
            auto* action = gateways->addAction(router->name() + "  (" + router->ip() + ")");
            choices->addAction(action);
            action->setCheckable(true);
            action->setChecked(router->id() == d->gatewayRouter());
            connect(action, &QAction::triggered, this, [this, d, router] {
                changeGateway(d, router);
            });
        }
        menu.addAction("Delete " + d->name(), [this, id] { removeDevice(id); });
    } else if (auto* l = dynamic_cast<LinkItem*>(hit); l && !l->isDeviceLink()) {
        const int id = l->id();
        const QString label = l->a()->name() + " - " + l->b()->name();
        menu.addAction("Configure link...", [this, l] { configureLink(l->a(), l->b(), l); });
        if (l->state() == LinkState::Failed)
            menu.addAction("Restore link " + label, [this, id] { emit restoreLinkRequested(id); });
        else
            menu.addAction("Fail link " + label, [this, id] { emit failLinkRequested(id); });
        menu.addAction("Delete link", [this, id] { removeLink(id); });
    } else {
        menu.addAction("Fit to window", [this] { fitAll(); });
        menu.addAction("Clear highlights", [this] { resetHighlights(); });
    }
    menu.exec(e->globalPos());
}

void TopologyView::setMotions(std::vector<PacketMotion> motions) {
    segments_.clear();
    segments_.resize(motions.size());
    QSet<QPair<int, int>> directions;
    for (const auto& packet : motions) directions.insert({packet.from, packet.to});

    // Fit each direction independently. Precompute both frames so painting only interpolates.
    for (std::size_t first = 0; first < motions.size();) {
        const int from = motions[first].from;
        const int to = motions[first].to;
        const bool duplex = directions.contains({to, from});
        auto end = first;
        while (end < motions.size() && motions[end].from == from && motions[end].to == to)
            ++end;

        for (int frame = 0; frame < 2; ++frame) {
            double occupied = 0;
            for (auto i = first; i < end; ++i) {
                const auto& packet = motions[i];
                auto& segment = segments_[i];
                segment.from = from;
                segment.to = to;
                segment.packetId = packet.packetId;
                segment.duplex = duplex;
                const double progress = frame ? packet.end : packet.start;
                // Compress the 1..65535 byte range while keeping small packets visible.
                const double length = 0.045 + 0.38 * qSqrt(packet.sizeBytes / 65535.0);
                const double serialized = qMin(1.0, progress * 4);
                const double visible = progress == 1 ? 0 : length * serialized;
                segment.tail[frame] = occupied;
                occupied += visible;
                segment.head[frame] = occupied;
            }
            const double scale = occupied > 0.85 ? 0.85 / occupied : 1.0;
            const double freeSpace = 1 - occupied * scale;
            for (auto i = first; i < end; ++i) {
                const double progress = frame ? motions[i].end : motions[i].start;
                const double offset = freeSpace * qMax(0.0, (progress - 0.25) / 0.75);
                auto& segment = segments_[i];
                segment.tail[frame] = segment.tail[frame] * scale + offset;
                segment.head[frame] = segment.head[frame] * scale + offset;
                // Slide into the destination at full length, clipping the leading edge there.
                if (frame == 1 && progress == 1)
                    segment.head[1] += segment.head[0] - segment.tail[0];
            }
        }
        first = end;
    }
    progress_ = 0;
    viewport()->update();
}

void TopologyView::setPlaybackProgress(double fraction) {
    progress_ = fraction;
    if (!segments_.empty()) viewport()->update();
}

void TopologyView::drawForeground(QPainter* painter, const QRectF&) {
    static const QColor colors[] = {
        QColor("#00e6ff"), QColor("#ffb020"), QColor("#ff58bc"),
        QColor("#52f58a"), QColor("#bf9aff"), QColor("#ff634f")
    };
    painter->save();
    painter->setRenderHint(QPainter::Antialiasing);
    for (const auto& segment : segments_) {
        const auto* from = routers_.value(segment.from);
        const auto* to = routers_.value(segment.to);
        if (!from || !to) continue;
        QLineF line(from->scenePos(), to->scenePos());
        const double length = line.length();
        if (length < 1) continue;
        if (segment.duplex) line.translate(2.0 * (line.normalVector().unitVector().p2() - line.p1()));
        const double inset = qMin(0.36, 34.0 / length);
        auto position = [&](const double endpoints[2]) {
            const double t = endpoints[0] + (endpoints[1] - endpoints[0]) * progress_;
            return inset + (1 - 2 * inset) * qMin(1.0, t);
        };
        const double tail = position(segment.tail);
        const double head = position(segment.head);
        if (head <= tail) continue;
        const double gap = qMin(0.75 / length, (head - tail) * 0.08);
        painter->setPen(QPen(colors[segment.packetId % 6], segment.duplex ? 3.0 : 5.5,
                             Qt::SolidLine, Qt::FlatCap));
        painter->drawLine(line.pointAt(tail + gap), line.pointAt(head - gap));
    }
    painter->restore();
}

void TopologyView::drawBackground(QPainter* p, const QRectF& rect) {
    p->fillRect(rect, QColor("#f4f6f9"));
    p->setPen(QPen(QColor("#e1e6ee"), 0));
    // Skip the grid when its lines would overlap at the fitted scale.
    const int step = 40;
    if (transform().m11() * step < 4) return;
    const qreal left = qFloor(rect.left() / step) * step;
    const qreal top = qFloor(rect.top() / step) * step;
    for (qreal x = left; x < rect.right(); x += step) p->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
    for (qreal y = top; y < rect.bottom(); y += step) p->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
}
