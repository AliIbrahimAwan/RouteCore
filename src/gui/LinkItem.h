// Edge between two nodes with a cost label; colors for normal/failed/MST/shortest path.
#pragma once
#include <QGraphicsItem>
#include <QLineF>

class NodeItem;

enum class LinkState { Normal, Failed, Mst, Path };

class LinkItem : public QGraphicsItem {
public:
    // deviceLink = true -> dashed device-to-gateway cable (no cost, not selectable).
    LinkItem(int id, NodeItem* a, NodeItem* b, int cost, bool deviceLink);

    int id() const { return id_; }
    NodeItem* a() const { return a_; }
    NodeItem* b() const { return b_; }
    int cost() const { return cost_; }
    void setCost(int cost);
    bool isDeviceLink() const { return deviceLink_; }
    LinkState state() const { return state_; }
    void setState(LinkState s);

    void updatePosition();      // call when an endpoint moved
    void detach();              // unregister from both endpoints before deleting

    QRectF boundingRect() const override;
    QPainterPath shape() const override;
    void paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget* w) override;

private:
    int id_;
    NodeItem* a_;
    NodeItem* b_;
    int cost_;
    bool deviceLink_;
    LinkState state_ = LinkState::Normal;
    QLineF line_;
};
