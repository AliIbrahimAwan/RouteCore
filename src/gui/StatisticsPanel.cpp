#include "StatisticsPanel.h"
#include <QLabel>
#include <QVBoxLayout>
#include <QGroupBox>

StatisticsPanel::StatisticsPanel(QWidget* parent) : QScrollArea(parent) {
    setWidgetResizable(true);
    setFrameShape(QFrame::NoFrame);
    auto body = new QWidget;
    auto layout = new QVBoxLayout(body);
    auto section = [&](const QString& title, const QString& name) {
        auto box = new QGroupBox(title);
        auto content = new QVBoxLayout(box);
        auto label = new QLabel;
        label->setObjectName(name);
        label->setTextInteractionFlags(Qt::TextSelectableByMouse);
        content->addWidget(label);
        layout->addWidget(box);
        return label;
    };
    traffic_ = section("Traffic", "trafficStats");
    rates_ = section("Performance", "rateStats");
    delay_ = section("Delivered packets", "delayStats");
    drops_ = section("Drop reasons", "dropStats");
    rates_->setToolTip("Percentages use delivered and dropped packets only.\n"
                       "Throughput uses delivered bits over elapsed simulation time.");
    layout->addStretch();
    setWidget(body);
    setStats({});
}

void StatisticsPanel::setStats(const SimulationStats& s) {
    auto ms = [](double value) { return QString::number(value, 'f', 6) + " ms"; };
    const QString unavailable = "—";
    auto percent = [&](double n) {
        return s.completed() ? QString::number(n, 'f', 2) + "%" : unavailable;
    };
    traffic_->setText(QString("Elapsed: %1\nScheduled: %2    Active: %3\nSent: %4 (%5 bytes)\n"
                              "Delivered: %6 (%7 bytes)\nDropped: %8\nQueued: %9    Peak queued: %10")
        .arg(ms(s.timeMs)).arg(s.scheduled).arg(s.active()).arg(s.sent).arg(s.sentBytes)
        .arg(s.delivered).arg(s.deliveredBytes).arg(s.dropped).arg(s.queued).arg(s.peakQueued));
    rates_->setText(QString("Delivery: %1    Loss: %2\nThroughput: %3")
        .arg(percent(s.deliveryPercent()), percent(s.lossPercent()),
             s.timeMs > 0 ? QString::number(s.throughputMbps(), 'g', 7) + " Mbps" : unavailable));
    delay_->setText(s.delivered ?
        QString("Average delay: %1\nMinimum: %2\nMaximum: %3\n\nMean queueing: %4\n"
                "Mean transmission: %5\nMean propagation: %6\nMean hops: %7")
            .arg(ms(s.averageDelayMs()), ms(s.minDelayMs), ms(s.maxDelayMs), ms(s.averageQueueMs()),
                 ms(s.averageTransmissionMs()), ms(s.averagePropagationMs()),
                 QString::number(s.averageHops(), 'f', 2))
        : QString("No deliveries yet"));
    drops_->setText(QString("Queue full: %1    TTL expired: %2\nNo route: %3    Link down: %4")
        .arg(s.queueDrops).arg(s.ttlDrops).arg(s.noRouteDrops).arg(s.linkDrops));
}
