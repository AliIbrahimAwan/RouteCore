// Implementation of PacketPanel.h.
#include "PacketPanel.h"
#include <QComboBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QSlider>
#include <QVBoxLayout>

PacketPanel::PacketPanel(QWidget* parent) : QWidget(parent) {
    src_ = new QComboBox;
    dst_ = new QComboBox;
    send_ = new QPushButton("Send packet");
    step_ = new QPushButton("Step");
    play_ = new QPushButton("Play");
    speed_ = new QSlider(Qt::Horizontal);
    speed_->setRange(100, 1500);
    speed_->setValue(500);
    speedLabel_ = new QLabel("500 ms / tick");
    tickLabel_ = new QLabel("Tick: 0");

    auto* form = new QFormLayout;
    form->addRow("From device:", src_);
    form->addRow("To device:", dst_);

    auto* buttons = new QHBoxLayout;
    buttons->addWidget(step_);
    buttons->addWidget(play_);

    auto* lay = new QVBoxLayout(this);
    lay->addLayout(form);
    lay->addWidget(send_);
    lay->addSpacing(8);
    lay->addLayout(buttons);
    lay->addWidget(speed_);
    lay->addWidget(speedLabel_);
    lay->addWidget(tickLabel_);
    lay->addStretch();

    timer_.setInterval(speed_->value());
    connect(&timer_, &QTimer::timeout, this, &PacketPanel::stepRequested);
    connect(speed_, &QSlider::valueChanged, this, [this](int ms) {
        timer_.setInterval(ms);
        speedLabel_->setText(QString("%1 ms / tick").arg(ms));
    });
    connect(step_, &QPushButton::clicked, this, &PacketPanel::stepRequested);
    connect(play_, &QPushButton::clicked, this, &PacketPanel::togglePlay);
    connect(send_, &QPushButton::clicked, this, [this] {
        if (src_->currentIndex() < 0 || dst_->currentIndex() < 0) return;
        emit sendRequested(src_->currentData().toInt(), dst_->currentData().toInt());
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

void PacketPanel::setTick(int tick) { tickLabel_->setText(QString("Tick: %1").arg(tick)); }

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
