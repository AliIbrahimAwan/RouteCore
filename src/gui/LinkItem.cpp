// Implementation of LinkItem.h.
#include "LinkItem.h"

#include <QPainter>
#include <QPainterPathStroker>
#include <QStyleOptionGraphicsItem>
#include "NodeItem.h"

LinkItem::LinkItem(int id, NodeItem* a, NodeItem* b, LinkSettings settings, bool deviceLink)
    : id_(id), a_(a), b_(b), deviceLink_(deviceLink) {
    if (!deviceLink) setSettings(settings);
    setZValue(1);
    setFlag(ItemIsSelectable, !deviceLink);
    a_->addLink(this);
    b_->addLink(this);
    updatePosition();
}

void LinkItem::detach() {
    a_->removeLink(this);
    b_->removeLink(this);
}

void LinkItem::setSettings(LinkSettings settings) {
    if (!settings.valid()) return;
    settings_ = settings;
    update();
}

void LinkItem::setState(LinkState s) {
    state_ = s;
    update();
}

void LinkItem::updatePosition() {
    prepareGeometryChange();
    line_ = QLineF(a_->scenePos(), b_->scenePos());
}

QRectF LinkItem::boundingRect() const {
    return QRectF(line_.p1(), line_.p2()).normalized().adjusted(-8, -8, 8, 8);
}

QPainterPath LinkItem::shape() const {
    QPainterPath path;
    path.moveTo(line_.p1());
    path.lineTo(line_.p2());
    QPainterPathStroker stroker;
    stroker.setWidth(14);
    return stroker.createStroke(path);
}

void LinkItem::paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget*) {
    p->setRenderHint(QPainter::Antialiasing);

    QPen pen(QColor("#142e56"), 8, Qt::SolidLine, Qt::RoundCap);
    if (deviceLink_) {
        pen = QPen(QColor("#a0aec0"), 1.5, Qt::DashLine);
    } else {
        switch (state_) {
            case LinkState::Normal: break;
            case LinkState::Failed: pen = QPen(QColor("#e53e3e"), 2.5, Qt::DashLine); break;
            case LinkState::Mst:    pen = QPen(QColor("#2f9e5b"), 5); break;
            case LinkState::Path:   pen = QPen(QColor("#ff9f1a"), 5); break;
        }
        if (opt->state & QStyle::State_Selected) {
            p->setPen(QPen(QColor("#93c5fd"), 12));
            p->drawLine(line_);
        }
    }
    p->setPen(pen);
    p->drawLine(line_);
}
