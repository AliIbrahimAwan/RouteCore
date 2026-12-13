// Panel to pick source/destination device, send a packet, step/play/pause and set tick speed.
#pragma once
#include <QTimer>
#include <QVector>
#include <QWidget>

class QComboBox;
class QLabel;
class QPushButton;
class QSlider;

class PacketPanel : public QWidget {
    Q_OBJECT
public:
    struct DeviceRow { int id; QString label; };

    explicit PacketPanel(QWidget* parent = nullptr);

    void setDevices(const QVector<DeviceRow>& rows);   // keeps the current selection if possible
    void setTick(int tick);
    void stopPlaying();

signals:
    void sendRequested(int srcDevice, int dstDevice);
    void stepRequested();
    void playToggled(bool playing);

private:
    void togglePlay();

    QComboBox* src_;
    QComboBox* dst_;
    QPushButton* send_;
    QPushButton* step_;
    QPushButton* play_;
    QSlider* speed_;
    QLabel* speedLabel_;
    QLabel* tickLabel_;
    QTimer timer_;
};
