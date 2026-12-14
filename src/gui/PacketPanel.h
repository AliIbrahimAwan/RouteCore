// Panel to pick source/destination device, send a packet, step/play/pause and set tick speed.
#pragma once
#include <QTimer>
#include <QVector>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;
class QSpinBox;

struct PacketRequest {
    int source;
    int destination;
    int sizeBytes;
    int count;
    int intervalMs;
    int ttl;
};

class PacketPanel : public QWidget {
    Q_OBJECT
public:
    struct DeviceRow { int id; QString label; };

    explicit PacketPanel(QWidget* parent = nullptr);

    void setDevices(const QVector<DeviceRow>& rows);   // keeps the current selection if possible
    void resetPlayback();
    void stopPlaying();

signals:
    void sendRequested(PacketRequest request);
    void stepRequested();
    void playToggled(bool playing);

private:
    void togglePlay();
    void updateCapacity();

    static constexpr int maxActivePackets = 10000;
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
};
