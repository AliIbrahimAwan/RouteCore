#pragma once
#include <QScrollArea>
#include "model/Packet.h"

class QLabel;

class StatisticsPanel : public QScrollArea {
public:
    explicit StatisticsPanel(QWidget* parent = nullptr);
    void setStats(const SimulationStats& stats);

private:
    QLabel *traffic_, *rates_, *delay_, *drops_;
};
