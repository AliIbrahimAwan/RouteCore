// QGraphicsView canvas: drag-and-drop nodes, draw links, show link properties, highlight paths/MST/failures.
#pragma once
#include <QGraphicsView>
#include <QMap>
#include <QPointF>
#include <QString>
#include <QVector>
#include "LinkItem.h"
#include "model/DeviceType.h"
#include "model/Packet.h"

class Network;
class DeviceItem;
class QGraphicsScene;
class RouterItem;

// Plain copy of what is on the canvas. Later: feed this into NetworkService (ids may have gaps).
struct RouterData { int id; QString name; QString ip; QPointF pos; int queueCapacity; };
struct DeviceData { int id; QString name; QString ip; DeviceType type; int gatewayRouter; QPointF pos; };
struct LinkData   { int id; int a; int b; LinkSettings settings; bool up; };
struct TopologySnapshot {
    QVector<RouterData> routers;
    QVector<DeviceData> devices;
    QVector<LinkData> links;
};

class TopologyView : public QGraphicsView {
    Q_OBJECT
public:
    enum class Mode { Select, AddRouter, AddPC, AddMobile, AddServer, AddLink };

    explicit TopologyView(QWidget* parent = nullptr);

    void setMode(Mode m);
    Mode mode() const { return mode_; }

    // ---- building the topology (return the new id, or -1 if rejected) ----
    int addRouter(const QString& name, const QString& ip, QPointF pos);
    int addRouter(QPointF pos);                                    // auto name/IP
    int addDevice(const QString& name, const QString& ip, DeviceType type, int gatewayRouter, QPointF pos);
    int addDevice(DeviceType type, int gatewayRouter, QPointF pos);  // auto name/IP
    int addLink(int routerA, int routerB, LinkSettings settings);
    void loadNetwork(const Network& network);
    void clearAll();
    void loadDemo();                                               // 5 routers, 4 devices, 6 links
    TopologySnapshot snapshot() const;

    // ---- visual states (called by MainWindow when the core reports results) ----
    void setLinkState(int linkId, LinkState state);
    void highlightLinks(const QVector<int>& linkIds, LinkState state);
    void highlightPath(const QVector<int>& routerIds);             // orange path along these routers
    void clearMstHighlights();
    void resetHighlights();                                        // keeps failed links failed
    void setMotions(std::vector<PacketMotion> motions);
    void setPlaybackProgress(double fraction);
    void fitAll();

signals:
    void modeChanged(Mode mode);
    void logMessage(const QString& text);
    void statusHint(const QString& text);
    void topologyChanged(int changedLink = -1);
    void topologyCleared();
    void routingTableRequested(int routerId);
    void failLinkRequested(int linkId);
    void restoreLinkRequested(int linkId);

protected:
    void mousePressEvent(QMouseEvent* e) override;
    void mouseDoubleClickEvent(QMouseEvent* e) override;
    void keyPressEvent(QKeyEvent* e) override;
    void wheelEvent(QWheelEvent* e) override;
    void contextMenuEvent(QContextMenuEvent* e) override;
    void drawForeground(QPainter* painter, const QRectF& rect) override;
    void drawBackground(QPainter* p, const QRectF& rect) override;

private:
    QString availableIp(int gateway) const;
    void changeGateway(DeviceItem* device, RouterItem* router);
    void attachDevice(DeviceItem* device, RouterItem* router);
    bool identityAvailable(const QString& name, const QString& ip) const;
    void handleModeClick(QPointF scenePos, QGraphicsItem* hit);
    void cancelPending();
    void deleteSelected();
    void removeRouter(int id);
    void removeDevice(int id);
    void removeLink(int id);
    void configureLink(NodeItem* a, NodeItem* b, LinkItem* existing = nullptr);
    LinkItem* findLink(int routerA, int routerB) const;
    int nearestRouter(QPointF pos) const;
    static QPointF snap(QPointF p);

    struct Segment {
        int from, to, packetId;
        double tail[2], head[2]; // endpoints at the current and next simulation events
        bool duplex;
    };
    std::vector<Segment> segments_;
    double progress_ = 0;
    QGraphicsScene* scene_;
    Mode mode_ = Mode::Select;
    NodeItem* pendingLinkStart_ = nullptr;

    QMap<int, RouterItem*> routers_;
    QMap<int, DeviceItem*> devices_;
    QMap<int, LinkItem*> links_;
    int nextRouterId_ = 0;
    int nextDeviceId_ = 0;
    int nextLinkId_ = 0;
    QMap<int, int> deviceCounters_;       // per DeviceType, for auto names
};
