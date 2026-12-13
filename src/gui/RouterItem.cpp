// Implementation of RouterItem.h.
#include "RouterItem.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>

QRectF RouterItem::boundingRect() const { return QRectF(-54, -32, 108, 68); }

void RouterItem::paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget*) {
    p->setRenderHint(QPainter::Antialiasing);
    const QColor body = highlighted() ? QColor("#ff9f1a") : QColor("#2f6fdd");

    // antennas
    p->setPen(QPen(QColor("#33415c"), 2));
    p->drawLine(QPointF(-16, -16), QPointF(-22, -28));
    p->drawLine(QPointF(16, -16), QPointF(22, -28));

    // body
    p->setPen(QPen(body.darker(135), 2));
    p->setBrush(body);
    p->drawRoundedRect(QRectF(-32, -16, 64, 32), 8, 8);

    // name
    QFont f = p->font();
    f.setBold(true);
    f.setPointSize(10);
    p->setFont(f);
    p->setPen(highlighted() ? QColor("#382100") : QColor(Qt::white));
    p->drawText(QRectF(-32, -16, 64, 32), Qt::AlignCenter, name());

    // ip
    f.setBold(false);
    f.setPointSize(8);
    p->setFont(f);
    p->fillRect(QRectF(-49, 18, 98, 16), QColor("#f4f6f9"));
    p->setPen(QColor("#334155"));
    p->drawText(QRectF(-54, 18, 108, 16), Qt::AlignCenter, ip());

    if (opt->state & QStyle::State_Selected) {
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QColor("#111827"), 1, Qt::DashLine));
        p->drawRoundedRect(QRectF(-38, -22, 76, 44), 10, 10);
    }
}
