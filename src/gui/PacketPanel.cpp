// Implementation of PacketPanel.h.
#include "PacketPanel.h"
#include "model/Link.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QSpinBox>
#include <QVBoxLayout>

PacketPanel::PacketPanel(QWidget* parent) : QWidget(parent) {
    src_ = new QComboBox;
    dst_ = new QComboBox;
    send_ = new QPushButton("Send packets");
    send_->setProperty("primary", true);
    step_ = new QPushButton("Step");
    play_ = new QPushButton("Play");
    speed_ = new QSlider(Qt::Horizontal);
    speed_->setRange(100, 1500);
    speed_->setValue(500);
    speedLabel_ = new QLabel("500 ms playback interval (max)");
    statistics_ = new QLabel;
    statistics_->setWordWrap(true);
    auto* form = new QFormLayout;
    form->addRow("From device:", src_);
    form->addRow("To device:", dst_);

    auto addInput = [form](const QString& label, int minimum, int maximum, int value) {
        auto* input = new QSpinBox;
        input->setRange(minimum, maximum);
        input->setValue(value);
        form->addRow(label, input);
        return input;
    };
    sizeBytes_ = addInput("Packet size (bytes)", 1, 65535, 1500);
    count_ = addInput("Packet count", 1, maxActivePackets, 1);
    interval_ = addInput("Send interval (ms)", 0, 10000, 0);
    interval_->setSpecialValueText("0 (simultaneous)");
    ttl_ = addInput("TTL (hops)", 1, 255, 16);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(step_);
    buttons->addWidget(play_);
    auto* reset = new QPushButton("Reset");
    buttons->addWidget(reset);
    connect(reset, &QPushButton::clicked, this, &PacketPanel::resetRequested);

    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    capacity_ = new QLabel;
    capacity_->setWordWrap(true);
    lay->addWidget(capacity_);
    lay->addWidget(send_);
    lay->addSpacing(8);
    lay->addLayout(buttons);
    lay->addWidget(speed_);
    lay->addWidget(speedLabel_);
    lay->addWidget(statistics_);
    lay->addWidget(new QLabel("Segment color identifies the packet.\nLonger segments carry more bytes."));
    lay->addStretch();

    timer_.setInterval(16);
    timer_.setTimerType(Qt::PreciseTimer);
    connect(&timer_, &QTimer::timeout, this, [this] {
        double remaining = elapsed_.restart();
        // Carry unused frame time across closely spaced simulation events.
        while (timer_.isActive()) {
            const double duration = speed_->value() * durationScale_;
            const double left = (1.0 - progress_) * duration;
            if (remaining < left) {
                progress_ += remaining / duration;
                break;
            }
            remaining -= left;
            progress_ = 0;
            emit stepRequested();
        }
        emit playbackProgress(progress_);
    });
    connect(speed_, &QSlider::valueChanged, this, [this](int ms) {
        speedLabel_->setText(QString("%1 ms playback interval (max)").arg(ms));
    });
    connect(step_, &QPushButton::clicked, this, [this] {
        progress_ = 0;
        emit stepRequested();
    });
    connect(play_, &QPushButton::clicked, this, &PacketPanel::togglePlay);
    connect(count_, &QSpinBox::valueChanged, this, &PacketPanel::updateCapacity);
    connect(src_, &QComboBox::currentIndexChanged, this, &PacketPanel::updateCapacity);
    connect(dst_, &QComboBox::currentIndexChanged, this, &PacketPanel::updateCapacity);
    setStats({});
    connect(send_, &QPushButton::clicked, this, [this] {
        emit sendRequested({src_->currentData().toInt(), dst_->currentData().toInt(),
                            sizeBytes_->value(), count_->value(), interval_->value(), ttl_->value()});
    });
}

void PacketPanel::setDevices(const QVector<DeviceRow>& rows) {
    const QVariant oldSrc = src_->currentData(), oldDst = dst_->currentData();
    src_->clear();
    dst_->clear();
    for (const DeviceRow& r : rows) {
        src_->addItem(r.label, r.id);
        dst_->addItem(r.label, r.id);
    }
    int i = src_->findData(oldSrc);
    if (i >= 0) src_->setCurrentIndex(i);
    i = dst_->findData(oldDst);
    if (i >= 0) dst_->setCurrentIndex(i);
    // never default to sending a packet to yourself
    if (dst_->count() > 1 && src_->currentIndex() == dst_->currentIndex())
        dst_->setCurrentIndex((src_->currentIndex() + 1) % dst_->count());
}

void PacketPanel::updateCapacity() {
    const int remaining = maxActivePackets - pendingPackets_;
    const bool fits = count_->value() <= remaining;
    const bool endpoints = src_->currentIndex() >= 0 && dst_->currentIndex() >= 0 &&
                           src_->currentData() != dst_->currentData();
    send_->setEnabled(fits && endpoints);
    if (!endpoints) {
        capacity_->setText(src_->count() < 2 ? "Add two devices to send packets."
                                            : "Choose different source and destination devices.");
        return;
    }
    capacity_->setText(fits ? QString("Pending packets: %1 / %2").arg(pendingPackets_).arg(maxActivePackets)
                            : QString("%1 slots left. Reduce count or reset.").arg(remaining));
}

void PacketPanel::setNextDelay(double simulationMs) {
    // Keep short bursts visible and skip long stretches of idle simulation time.
    durationScale_ = qBound(0.08, simulationMs / LinkSettings::propagationMs, 1.0);
    progress_ = 0;
}

void PacketPanel::setStats(const SimulationStats& stats) {
    pendingPackets_ = stats.active();
    updateCapacity();
    if (!pendingPackets_) {
        progress_ = 0;
        stopPlaying();
    }
    step_->setEnabled(pendingPackets_ > 0);
    play_->setEnabled(pendingPackets_ > 0);
    statistics_->setText(QString("Time: %1 ms    Scheduled: %2\nSent: %3    Delivered: %4    Dropped: %5\n"
                                 "Queued: %6    Sending: %7    In transit: %8\nAverage delay: %9 ms")
        .arg(stats.timeMs, 0, 'f', 6).arg(stats.scheduled).arg(stats.sent).arg(stats.delivered)
        .arg(stats.dropped).arg(stats.queued).arg(stats.transmitting).arg(stats.inTransit)
        .arg(stats.averageDelayMs(), 0, 'f', 6));
}

void PacketPanel::resetPlayback() {
    setStats({});
    speed_->setValue(500);
}

void PacketPanel::togglePlay() {
    const bool start = !timer_.isActive();
    if (start) {
        elapsed_.start();
        timer_.start();
    } else {
        timer_.stop();
    }
    play_->setText(start ? "Pause" : "Play");
    emit playToggled(start);
}

void PacketPanel::stopPlaying() {
    if (!timer_.isActive()) return;
    timer_.stop();
    play_->setText("Play");
    emit playToggled(false);
}
