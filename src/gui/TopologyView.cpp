// Implementation of TopologyView.h.
#include "TopologyView.h"
#include <QContextMenuEvent>
#include <QActionGroup>
#include <QGraphicsScene>
#include <QInputDialog>
#include <QKeyEvent>
#include <QMenu>
#include <QMouseEvent>
#include <QPainter>
#include <QWheelEvent>
#include <QtMath>
#include "DeviceItem.h"
#include "RouterItem.h"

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
        case Mode::Select:    emit statusHint("Select: drag nodes, double-click a link to edit its cost, right-click for more, Del deletes"); break;
        case Mode::AddRouter: emit statusHint("Click on empty space to place a router"); break;
        case Mode::AddPC:     emit statusHint("Click to place a PC (connects to the nearest router)"); break;
        case Mode::AddMobile: emit statusHint("Click to place a mobile (connects to the nearest router)"); break;
        case Mode::AddServer: emit statusHint("Click to place a server (connects to the nearest router)"); break;
        case Mode::AddLink:   emit statusHint("Click a router, then another router to link them (Esc cancels)"); break;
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
    if (name.isEmpty() || ip.isEmpty() || !identityAvailable(name, ip)) return -1;
    const int id = nextRouterId_++;
    auto* item = new RouterItem(id, name, ip);
    item->setPos(snap(pos));
    scene_->addItem(item);
    routers_.insert(id, item);
    emit topologyChanged();
    return id;
}

int TopologyView::addRouter(QPointF pos) {
    for (int n = nextRouterId_ + 1; n <= 255 * 254; ++n) {
        const QString ip = QString("192.168.%1.%2").arg(1 + (n - 1) / 254).arg(1 + (n - 1) % 254);
        const int id = addRouter(QString("R%1").arg(n), ip, pos);
        if (id >= 0) return id;
    }
    emit logMessage("Router address pool exhausted.");
    return -1;
}

void TopologyView::attachDevice(DeviceItem* device, RouterItem* router) {
    if (auto* old = device->gatewayLink()) {
        old->detach();
        delete old;
    }
    auto* cable = new LinkItem(-1, device, router, 0, true);
    scene_->addItem(cable);
    device->setGateway(router->id(), cable);
    device->setToolTip(QString("%1\nGateway: %2").arg(device->ip(), router->name()));
}

int TopologyView::addDevice(const QString& name, const QString& ip, DeviceType type,
                            int gatewayRouter, QPointF pos) {
    RouterItem* gw = routers_.value(gatewayRouter, nullptr);
    if (!gw || name.isEmpty() || ip.isEmpty() || !identityAvailable(name, ip)) return -1;
    const int id = nextDeviceId_++;
    auto* item = new DeviceItem(id, name, ip, type, gatewayRouter);
    item->setPos(snap(pos));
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
    const int subnet = gatewayRouter + 1;
    for (int host = 10; host <= 254; ++host) {
        const QString ip = QString("10.%1.%2.%3").arg(subnet / 256).arg(subnet % 256).arg(host);
        const int id = addDevice(name, ip, type, gatewayRouter, pos);
        if (id >= 0) return id;
    }
    emit logMessage("No free device addresses for this gateway.");
    return -1;
}

int TopologyView::addLink(int a, int b, int cost) {
    if (a == b || !routers_.contains(a) || !routers_.contains(b) || findLink(a, b)) return -1;
    const int id = nextLinkId_++;
    auto* link = new LinkItem(id, routers_[a], routers_[b], cost, false);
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
    routers_.clear();
    devices_.clear();
    links_.clear();
    scene_->clear();        // deletes every item
    nextRouterId_ = nextDeviceId_ = nextLinkId_ = 0;
    deviceCounters_.clear();
    emit topologyChanged();
}

void TopologyView::loadDemo() {
    clearAll();
    const int r1 = addRouter("R1", "192.168.1.1", {100, 100});
    const int r2 = addRouter("R2", "192.168.1.2", {320, 100});
    const int r3 = addRouter("R3", "192.168.1.3", {100, 300});
    const int r4 = addRouter("R4", "192.168.1.4", {320, 300});
    const int r5 = addRouter("R5", "192.168.1.5", {540, 200});
    addDevice("PC1", "10.0.1.10", DeviceType::PC, r1, {20, 20});
    addDevice("Phone1", "10.0.2.20", DeviceType::MOBILE, r2, {400, 20});
    addDevice("Server1", "10.0.5.30", DeviceType::SERVER, r5, {640, 300});
    addDevice("PC2", "10.0.3.11", DeviceType::PC, r3, {20, 400});
    addLink(r1, r2, 4);
    addLink(r1, r3, 2);
    addLink(r2, r3, 1);
    addLink(r2, r4, 5);
    addLink(r3, r4, 8);
    addLink(r4, r5, 3);
    emit logMessage("Demo topology loaded (5 routers, 4 devices, 6 links).");
}

TopologySnapshot TopologyView::snapshot() const {
    TopologySnapshot s;
    for (auto* r : routers_) s.routers.append({r->id(), r->name(), r->ip(), r->scenePos()});
    for (auto* d : devices_)
        s.devices.append({d->id(), d->name(), d->ip(), d->deviceType(), d->gatewayRouter(), d->scenePos()});
    for (auto* l : links_)
        s.links.append({l->id(), l->a()->id(), l->b()->id(), l->cost(), l->state() != LinkState::Failed});
    return s;
}

// ------------------------------------------------------------------ visual states
void TopologyView::setLinkState(int linkId, LinkState state) {
    if (LinkItem* l = links_.value(linkId, nullptr)) {
        l->setState(state);
        emit topologyChanged();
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
            auto* r = dynamic_cast<RouterItem*>(hit);
            if (!r) break;
            if (!pendingLinkStart_) {
                pendingLinkStart_ = r;
                r->setHighlighted(true);
                emit statusHint("Now click the second router (Esc cancels)");
            } else if (r == pendingLinkStart_) {
                cancelPending();
            } else {
                RouterItem* a = pendingLinkStart_;
                cancelPending();
                if (findLink(a->id(), r->id())) { emit logMessage("These routers are already linked."); break; }
                bool ok = false;
                const int cost = QInputDialog::getInt(this, "Link cost", QString("Cost of %1 - %2:").arg(a->name(), r->name()),
                                                      1, 1, 999, 1, &ok);
                if (ok && addLink(a->id(), r->id(), cost) >= 0)
                    emit logMessage(QString("Linked %1 - %2 (cost %3).").arg(a->name(), r->name()).arg(cost));
                emit statusHint("Click a router, then another router to link them (Esc cancels)");
            }
            break;
        }
    }
}

void TopologyView::mouseDoubleClickEvent(QMouseEvent* e) {
    if (mode_ == Mode::Select) {
        if (auto* l = dynamic_cast<LinkItem*>(scene_->itemAt(mapToScene(e->pos()), transform())))
            if (!l->isDeviceLink()) { editCost(l); return; }
    }
    QGraphicsView::mouseDoubleClickEvent(e);
}

void TopologyView::editCost(LinkItem* l) {
    bool ok = false;
    const int cost = QInputDialog::getInt(this, "Link cost",
                                          QString("Cost of %1 - %2:").arg(l->a()->name(), l->b()->name()),
                                          l->cost(), 1, 999, 1, &ok);
    if (ok && cost != l->cost()) {
        l->setCost(cost);
        emit logMessage(QString("Cost of %1 - %2 set to %3.").arg(l->a()->name(), l->b()->name()).arg(cost));
        emit topologyChanged();
    }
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
    const qreal factor = e->angleDelta().y() > 0 ? 1.15 : 1.0 / 1.15;
    const qreal next = transform().m11() * factor;
    if (next < 0.3 || next > 3.0) return;
    scale(factor, factor);
}

void TopologyView::contextMenuEvent(QContextMenuEvent* e) {
    cancelPending();
    QGraphicsItem* hit = scene_->itemAt(mapToScene(e->pos()), transform());
    QMenu menu(this);

    if (auto* r = dynamic_cast<RouterItem*>(hit)) {
        const int id = r->id();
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
                if (d->gatewayRouter() == router->id()) return;
                attachDevice(d, router);
                emit topologyChanged();
                emit logMessage(QString("%1 now uses %2.").arg(d->name(), router->name()));
            });
        }
        menu.addAction("Delete " + d->name(), [this, id] { removeDevice(id); });
    } else if (auto* l = dynamic_cast<LinkItem*>(hit); l && !l->isDeviceLink()) {
        const int id = l->id();
        const QString label = l->a()->name() + " - " + l->b()->name();
        menu.addAction("Edit cost...", [this, l] { editCost(l); });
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

void TopologyView::drawBackground(QPainter* p, const QRectF& rect) {
    p->fillRect(rect, QColor("#f4f6f9"));
    p->setPen(QPen(QColor("#e1e6ee"), 0));
    const int step = 40;
    const qreal left = qFloor(rect.left() / step) * step;
    const qreal top = qFloor(rect.top() / step) * step;
    for (qreal x = left; x < rect.right(); x += step) p->drawLine(QPointF(x, rect.top()), QPointF(x, rect.bottom()));
    for (qreal y = top; y < rect.bottom(); y += step) p->drawLine(QPointF(rect.left(), y), QPointF(rect.right(), y));
}
