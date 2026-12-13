// Implementation of DeviceItem.h.
#include "DeviceItem.h"
#include <QPainter>
#include <QStyleOptionGraphicsItem>

QRectF DeviceItem::boundingRect() const { return QRectF(-46, -28, 92, 72); }

void DeviceItem::paint(QPainter* p, const QStyleOptionGraphicsItem* opt, QWidget*) {
    p->setRenderHint(QPainter::Antialiasing);

    QColor base;
    switch (type_) {
        case DeviceType::PC:     base = QColor("#2f9e5b"); break;
        case DeviceType::MOBILE: base = QColor("#8a5bd6"); break;
        case DeviceType::SERVER: base = QColor("#d98324"); break;
    }
    const QColor fill = highlighted() ? QColor("#ff9f1a") : base;
    const QPen outline(fill.darker(150), 2);

    p->setPen(outline);
    p->setBrush(fill);

    if (type_ == DeviceType::PC) {
        p->drawRoundedRect(QRectF(-16, -22, 32, 22), 3, 3);       // monitor
        p->setBrush(QColor("#e8f1ff"));
        p->drawRect(QRectF(-12, -18, 24, 14));                    // screen
        p->setBrush(fill);
        p->drawLine(QPointF(0, 0), QPointF(0, 6));
        p->drawLine(QPointF(-9, 6), QPointF(9, 6));               // stand
    } else if (type_ == DeviceType::MOBILE) {
        p->drawRoundedRect(QRectF(-9, -24, 18, 32), 4, 4);        // phone
        p->setBrush(QColor("#e8f1ff"));
        p->drawRect(QRectF(-6, -20, 12, 22));                     // screen
        p->setBrush(Qt::white);
        p->drawEllipse(QPointF(0, 5), 1.8, 1.8);                  // button
    } else {
        for (int i = 0; i < 3; ++i) {                             // rack units
            const QRectF r(-16, -24 + i * 10, 32, 9);
            p->setBrush(fill);
            p->drawRoundedRect(r, 2, 2);
            p->setBrush(QColor("#c6f6d5"));
            p->setPen(Qt::NoPen);
            p->drawEllipse(QPointF(-10, r.center().y()), 1.8, 1.8);   // led
            p->setPen(outline);
        }
    }

    p->setPen(Qt::NoPen);
    p->setBrush(QColor("#f4f6f9"));
    p->drawRoundedRect(QRectF(-45, 10, 90, 30), 5, 5);
    QFont f = p->font();
    f.setBold(true);
    f.setPointSize(9);
    p->setFont(f);
    p->setPen(QColor("#1a202c"));
    p->drawText(QRectF(-46, 10, 92, 16), Qt::AlignCenter, name());

    f.setBold(false);
    f.setPointSize(8);
    p->setFont(f);
    p->setPen(QColor("#4a5568"));
    p->drawText(QRectF(-46, 25, 92, 14), Qt::AlignCenter, ip());

    if (opt->state & QStyle::State_Selected) {
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(QColor("#111827"), 1, Qt::DashLine));
        p->drawRoundedRect(QRectF(-45, -27, 90, 69), 8, 8);
    }
}
