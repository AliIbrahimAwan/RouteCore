// Base class for anything a link can attach to (routers and devices): drag, snap, highlight.
#pragma once
#include <QGraphicsItem>
#include <QList>
#include <QString>

class LinkItem;

class NodeItem : public QGraphicsItem {
public:
    NodeItem(int id, const QString& name, const QString& ip);

    int id() const { return id_; }
    const QString& name() const { return name_; }
    const QString& ip() const { return ip_; }

    void setIp(const QString& ip) { ip_ = ip; update(); }
    void addLink(LinkItem* link);
    void removeLink(LinkItem* link);
    const QList<LinkItem*>& links() const { return links_; }

    void setHighlighted(bool on);
    bool highlighted() const { return highlighted_; }

protected:
    QVariant itemChange(GraphicsItemChange change, const QVariant& value) override;

private:
    int id_;
    QString name_;
    QString ip_;
    QList<LinkItem*> links_;
    bool highlighted_ = false;
};
