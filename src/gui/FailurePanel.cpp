// Implementation of FailurePanel.h.
#include "FailurePanel.h"
#include <QBrush>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

static const int kIdRole = Qt::UserRole;
static const int kUpRole = Qt::UserRole + 1;

FailurePanel::FailurePanel(QWidget* parent) : QWidget(parent) {
    links_ = new QListWidget;
    report_ = new QListWidget;
    fail_ = new QPushButton("Fail selected link");
    restore_ = new QPushButton("Restore selected link");

    auto* lay = new QVBoxLayout(this);
    lay->addWidget(new QLabel("Links:"));
    lay->addWidget(links_, 2);
    lay->addWidget(fail_);
    lay->addWidget(restore_);
    summary_ = new QLabel("Reachability changes");
    lay->addWidget(summary_);
    lay->addWidget(report_, 2);

    connect(links_, &QListWidget::currentRowChanged, this, [this] { updateButtons(); });
    connect(fail_, &QPushButton::clicked, this, [this] {
        if (auto* it = links_->currentItem()) emit failRequested(it->data(kIdRole).toInt());
    });
    connect(restore_, &QPushButton::clicked, this, [this] {
        if (auto* it = links_->currentItem()) emit restoreRequested(it->data(kIdRole).toInt());
    });
    updateButtons();
}

void FailurePanel::setLinks(const QVector<LinkRow>& rows) {
    const QVariant keep = links_->currentItem() ? links_->currentItem()->data(kIdRole) : QVariant();
    links_->clear();
    for (const LinkRow& r : rows) {
        auto* it = new QListWidgetItem(r.up ? r.text : r.text + "   [DOWN]");
        it->setData(kIdRole, r.id);
        it->setData(kUpRole, r.up);
        if (!r.up) it->setForeground(QBrush(QColor("#e53e3e")));
        links_->addItem(it);
        if (keep.isValid() && keep.toInt() == r.id) links_->setCurrentItem(it);
    }
    updateButtons();
}

void FailurePanel::clearReport() {
    summary_->setText("Reachability changes");
    report_->clear();
}

void FailurePanel::setReport(const QStringList& lost, const QStringList& regained) {
    report_->clear();
    summary_->setText(QString("Router pairs lost: %1    Regained: %2")
                          .arg(lost.size()).arg(regained.size()));
    for (const QString& s : lost) {
        auto* it = new QListWidgetItem("Lost: " + s);
        it->setForeground(QBrush(QColor("#e53e3e")));
        report_->addItem(it);
    }
    for (const QString& s : regained) {
        auto* it = new QListWidgetItem("Regained: " + s);
        it->setForeground(QBrush(QColor("#2f9e5b")));
        report_->addItem(it);
    }
    if (lost.isEmpty() && regained.isEmpty()) report_->addItem("No change in router reachability.");
}

void FailurePanel::updateButtons() {
    auto* it = links_->currentItem();
    const bool has = it != nullptr;
    const bool up = has && it->data(kUpRole).toBool();
    fail_->setEnabled(has && up);
    restore_->setEnabled(has && !up);
}
