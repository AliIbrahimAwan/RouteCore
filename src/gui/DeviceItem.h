// Draggable end-device node (PC/mobile/server icon) on the canvas; remembers its gateway router.
#pragma once
#include "NodeItem.h"
#include "model/DeviceType.h"

class DeviceItem : public NodeItem {
public:
    DeviceItem(int id, const QString& name, const QString& ip, DeviceType type, int gatewayRouter)
        : NodeItem(id, name, ip), type_(type), gatewayRouter_(gatewayRouter) {}

    DeviceType deviceType() const { return type_; }
    int gatewayRouter() const { return gatewayRouter_; }
    LinkItem* gatewayLink() const { return gatewayLink_; }
    void setGateway(int routerId, LinkItem* cable) {
        gatewayRouter_ = routerId;
        gatewayLink_ = cable;
    }

    QRectF boundingRect() const override;
    void paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget* w) override;

private:
    DeviceType type_;
    int gatewayRouter_;
    LinkItem* gatewayLink_ = nullptr;
};
