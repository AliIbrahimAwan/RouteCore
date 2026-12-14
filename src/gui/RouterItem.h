// Draggable router node on the canvas.
#pragma once
#include "NodeItem.h"

class RouterItem : public NodeItem {
public:
    RouterItem(int id, const QString& name, const QString& ip) : NodeItem(id, name, ip) {}

    int queueCapacity = 50;  // packets per outgoing link

    QRectF boundingRect() const override;
    void paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget* w) override;
};
