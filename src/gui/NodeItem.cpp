// Implementation of NodeItem.h.
#include "NodeItem.h"
#include <QtMath>
#include "LinkItem.h"

NodeItem::NodeItem(int id, const QString& name, const QString& ip)
    : id_(id), name_(name), ip_(ip) {
    setFlag(ItemIsMovable, true);
    setFlag(ItemIsSelectable, true);
    setFlag(ItemSendsGeometryChanges, true);
    setZValue(2);
}

void NodeItem::addLink(LinkItem* link) { links_.append(link); }
void NodeItem::removeLink(LinkItem* link) { links_.removeAll(link); }

void NodeItem::setHighlighted(bool on) {
    highlighted_ = on;
    update();
}

QVariant NodeItem::itemChange(GraphicsItemChange change, const QVariant& value) {
    if (change == ItemPositionChange && scene()) {          // snap to a 10px grid
        QPointF p = value.toPointF();
        return QPointF(qRound(p.x() / 10.0) * 10.0, qRound(p.y() / 10.0) * 10.0);
    }
    if (change == ItemPositionHasChanged) {                 // keep attached links glued to us
        for (LinkItem* l : links_) l->updatePosition();
    }
    return QGraphicsItem::itemChange(change, value);
}
