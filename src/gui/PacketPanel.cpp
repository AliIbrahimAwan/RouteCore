// Implementation of PacketPanel.h.
#include "PacketPanel.h"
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
    step_ = new QPushButton("Step");
    play_ = new QPushButton("Play");
    speed_ = new QSlider(Qt::Horizontal);
    speed_->setRange(100, 1500);
    speed_->setValue(500);
    speedLabel_ = new QLabel("500 ms / playback step");
    statistics_ = new QLabel;
    statistics_->setWordWrap(true);
    statistics_->setText("Simulation time: --   Sent: --   Delivered: --\n"
                         "Queued: --   In transit: --   Dropped: --\nAverage delay: --");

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
    connect(reset, &QPushButton::clicked, this, &PacketPanel::resetPlayback);

    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    capacity_ = new QLabel;
    lay->addWidget(capacity_);
    lay->addWidget(send_);
    lay->addSpacing(8);
    lay->addLayout(buttons);
    lay->addWidget(speed_);
    lay->addWidget(speedLabel_);
    lay->addWidget(statistics_);
    lay->addStretch();

    timer_.setInterval(speed_->value());
    connect(&timer_, &QTimer::timeout, this, &PacketPanel::stepRequested);
    connect(speed_, &QSlider::valueChanged, this, [this](int ms) {
        timer_.setInterval(ms);
        speedLabel_->setText(QString("%1 ms / playback step").arg(ms));
    });
    connect(step_, &QPushButton::clicked, this, &PacketPanel::stepRequested);
    connect(play_, &QPushButton::clicked, this, &PacketPanel::togglePlay);
    connect(count_, &QSpinBox::valueChanged, this, &PacketPanel::updateCapacity);
    connect(src_, &QComboBox::currentIndexChanged, this, &PacketPanel::updateCapacity);
    connect(dst_, &QComboBox::currentIndexChanged, this, &PacketPanel::updateCapacity);
    updateCapacity();
    connect(send_, &QPushButton::clicked, this, [this] {
        // Reserve the whole batch until the simulator can report completions.
        pendingPackets_ += count_->value();
        updateCapacity();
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
    capacity_->setText(fits ? QString("Pending packets: %1 / %2").arg(pendingPackets_).arg(maxActivePackets)
                            : QString("%1 slots left. Reduce count or reset.").arg(remaining));
}

void PacketPanel::resetPlayback() {
    pendingPackets_ = 0;
    updateCapacity();
    stopPlaying();
    speed_->setValue(500);
}

void PacketPanel::togglePlay() {
    const bool start = !timer_.isActive();
    if (start) timer_.start(); else timer_.stop();
    play_->setText(start ? "Pause" : "Play");
    emit playToggled(start);
}

void PacketPanel::stopPlaying() {
    if (!timer_.isActive()) return;
    timer_.stop();
    play_->setText("Play");
    emit playToggled(false);
}
