// Implementation of LinkItem.h.
#include "LinkItem.h"
#include <QFontMetrics>
#include <QPainter>
#include <QPainterPathStroker>
#include <QStyleOptionGraphicsItem>
#include "NodeItem.h"

LinkItem::LinkItem(int id, NodeItem* a, NodeItem* b, int cost, bool deviceLink)
    : id_(id), a_(a), b_(b), cost_(cost), deviceLink_(deviceLink) {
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

void LinkItem::setCost(int cost) {
    cost_ = cost;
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
    return QRectF(line_.p1(), line_.p2()).normalized().adjusted(-30, -30, 30, 30);
}

QPainterPath LinkItem::shape() const {
    QPainterPath path;
    path.moveTo(line_.p1());
    path.lineTo(line_.p2());
    QPainterPathStroker stroker;
    stroker.setWidth(14);
    auto hitArea = stroker.createStroke(path);
    if (!deviceLink_) {
        QRectF label(0, 0, 38, 22);
        label.moveCenter(line_.center());
        QPainterPath badge;
        badge.addRoundedRect(label, 10, 10);
        hitArea = hitArea.united(badge);
    }
    return hitArea;
}

void LinkItem::paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget*) {
    p->setRenderHint(QPainter::Antialiasing);

    QPen pen(QColor("#718096"), 2);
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
            p->setPen(QPen(QColor("#93c5fd"), 8));
            p->drawLine(line_);
        }
    }
    p->setPen(pen);
    p->drawLine(line_);

    if (deviceLink_) return;

    // cost label in the middle
    const QString text = QString::number(cost_);
    QFont f = p->font();
    f.setBold(true);
    f.setPixelSize(12);
    p->setFont(f);
    QRectF box(0, 0, 38, 22);
    box.moveCenter(line_.center());
    p->setPen(QPen(pen.color(), 1));
    p->setBrush(QColor("#ffffff"));
    p->drawRoundedRect(box, 10, 10);
    p->setPen(state_ == LinkState::Failed ? QColor("#c53030") : QColor("#1a202c"));
    p->drawText(box, Qt::AlignCenter, text);
}
