// Panel to pick source/destination device, send a packet, step/play/pause and set tick speed.
#pragma once
#include "model/Packet.h"
#include <QTimer>
#include <QElapsedTimer>
#include <QVector>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;

class PacketPanel : public QWidget {
    Q_OBJECT
public:
    struct DeviceRow { int id; QString label; };

    explicit PacketPanel(QWidget* parent = nullptr);

    void setDevices(const QVector<DeviceRow>& rows);   // keeps the current selection if possible
    void resetPlayback();
    void setStats(const SimulationStats& stats);
    void stopPlaying();
    void setNextDelay(double simulationMs);

signals:
    void sendRequested(PacketRequest request);
    void stepRequested();
    void playbackProgress(double fraction);
    void resetRequested();
    void playToggled(bool playing);

private:
    void togglePlay();
    void updateCapacity();

    static constexpr int maxActivePackets = SimulationStats::maxActive;
    int pendingPackets_ = 0;
    QLabel* capacity_;

    QComboBox* src_;
    QComboBox* dst_;
    QPushButton* send_;
    QPushButton* step_;
    QPushButton* play_;
    QSlider* speed_;
    QLabel* speedLabel_;
    QSpinBox* sizeBytes_;
    QSpinBox* count_;
    QSpinBox* interval_;
    QSpinBox* ttl_;
    QLabel* statistics_;
    QTimer timer_;
    QElapsedTimer elapsed_;
    double progress_ = 0;
    double durationScale_ = 1;
};
