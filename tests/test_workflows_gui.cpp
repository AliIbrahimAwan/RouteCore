#include <doctest/doctest.h>
#include <QAction>
#include <QApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSpinBox>
#include <QSlider>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWheelEvent>
#include "MainWindow.h"
#include "MstPanel.h"
#include "TopologyView.h"

namespace {
struct WindowRun {
    MainWindow window;
    TopologyView* view = window.findChild<TopologyView*>();
    QLabel* traffic = window.findChild<QLabel*>("trafficStats");

    WindowRun() {
        window.resize(1140, 720);
        window.show();
        QApplication::processEvents();
        REQUIRE(view);
        REQUIRE(traffic);
    }

    QPushButton* button(const QString& caption) {
        for (auto* b : window.findChildren<QPushButton*>())
            if (b->text() == caption) return b;
        FAIL("Missing button " << caption.toStdString());
        return nullptr;
    }

    void finish() {
        auto* step = button("Step");
        for (int i = 0; i < 500 && step->isEnabled(); ++i) step->click();
        REQUIRE_FALSE(step->isEnabled());
    }

    // Trigger the real File menu action and drive its nested Qt dialog loop.
    void choose(QKeySequence key, const QString& path, bool expectError = false) {
        QAction* action = nullptr;
        for (auto* a : window.findChildren<QAction*>())
            if (a->shortcut() == key) action = a;
        REQUIRE(action);
        bool selected = false;
        QString warning;
        QTimer timer;
        QObject::connect(&timer, &QTimer::timeout, &window, [&] {
            auto* modal = QApplication::activeModalWidget();
            if (auto* message = qobject_cast<QMessageBox*>(modal)) {
                warning = message->text();
                message->reject();
            } else if (auto* dialog = qobject_cast<QFileDialog*>(modal)) {
                auto* edit = dialog->findChild<QLineEdit*>("fileNameEdit");
                if (!edit || selected) { dialog->reject(); return; }
                edit->setText(QFileInfo(path).absoluteFilePath());
                selected = true;
                static_cast<QDialog*>(dialog)->accept();
            }
        });
        timer.start(20);
        action->trigger();
        timer.stop();
        INFO(warning.toStdString());
        REQUIRE(selected);
        REQUIRE(warning.isEmpty() == !expectError);
    }
};
}

TEST_CASE_FIXTURE(WindowRun, "File menu round trip preserves failed topology and replays traffic after repair") {
    QTemporaryDir dir;
    REQUIRE(dir.isValid());
    const auto network = dir.filePath("saved network.txt");
    const auto scenario = dir.filePath("saved traffic.txt");
    const QKeySequence load("Ctrl+Shift+O"), save("Ctrl+Shift+S");
    choose(QKeySequence::Open, SAMPLE_DIR "/sample_disconnected.txt");
    REQUIRE(view->snapshot().links.size() == 7);
    choose(load, SAMPLE_DIR "/packets_failure.txt");
    REQUIRE(traffic->text().contains("Scheduled: 5"));
    choose(load, SAMPLE_DIR "/sample_medium.txt", true);
    choose(QKeySequence::Open, SAMPLE_DIR "/packets_demo.txt", true);
    CHECK(traffic->text().contains("Scheduled: 5"));
    button("Step")->click();
    choose(save, scenario);
    choose(QKeySequence::Save, network);
    REQUIRE(QFileInfo::exists(network));
    REQUIRE(QFileInfo::exists(scenario));
    finish();
    CHECK(traffic->text().contains("Dropped: 3"));
    view->clearAll();
    choose(QKeySequence::Open, network);
    const auto snapshot = view->snapshot();
    REQUIRE(snapshot.links.size() == 7);
    CHECK_FALSE(snapshot.links[3].up);
    CHECK(traffic->text().contains("Sent: 0"));
    view->restoreLinkRequested(snapshot.links[3].id);
    choose(load, scenario);
    finish();
    CHECK(traffic->text().contains("Delivered: 5"));
    CHECK(traffic->text().contains("Dropped: 0"));
}

TEST_CASE_FIXTURE(WindowRun, "Only actual link edits invalidate traffic and cabling results") {
    button("Compare both")->click();
    auto* table = window.findChild<MstPanel*>()->findChild<QTableWidget*>();
    REQUIRE(table->rowCount() == 2);
    button("Send packets")->click();
    button("Step")->click();
    REQUIRE(button("Step")->isEnabled());
    const auto before = traffic->text();
    const auto snapshot = view->snapshot();
    const QPoint point = view->mapFromScene((snapshot.routers[0].pos + snapshot.routers[1].pos) / 2);
    for (bool change : {false, true}) {
        bool opened = false;
        QTimer timer;
        timer.setSingleShot(true);
        QObject::connect(&timer, &QTimer::timeout, &window, [&] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (!d) return;
            opened = true;
            if (change) d->findChild<QSpinBox*>()->setValue(777);
            d->accept();
        });
        timer.start(0);
        QTest::mouseDClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, point);
        REQUIRE(opened);
        if (!change) {
            CHECK(table->rowCount() == 2);
            CHECK(button("Step")->isEnabled());
            CHECK(traffic->text() == before);
        }
    }
    CHECK(table->rowCount() == 0);
    CHECK_FALSE(button("Step")->isEnabled());
    CHECK(traffic->text().contains("Sent: 0"));
}

TEST_CASE_FIXTURE(WindowRun, "Deleting a router leaves sparse IDs usable for failure, planning and playback") {
    const auto r1 = view->snapshot().routers.first().pos;
    QTest::mouseClick(view->viewport(), Qt::LeftButton, Qt::NoModifier, view->mapFromScene(r1));
    QTest::keyClick(view, Qt::Key_Delete);
    auto snapshot = view->snapshot();
    REQUIRE(snapshot.routers.size() == 4);
    REQUIRE(snapshot.devices.size() == 3);
    REQUIRE(snapshot.links.size() == 4);
    view->failLinkRequested(snapshot.links.last().id);
    button("Compare both")->click();
    auto* table = window.findChild<MstPanel*>()->findChild<QTableWidget*>();
    REQUIRE(table->rowCount() == 2);
    CHECK(table->item(0, 3)->text() == "2");
    view->restoreLinkRequested(snapshot.links.last().id);
    button("Send packets")->click();
    finish();
    CHECK(traffic->text().contains("Delivered: 1"));
}

TEST_CASE_FIXTURE(WindowRun, "Fit still allows zooming into a widely spaced topology") {
    Network net;
    net.addRouter("West", "192.168.1.1", -10000, 0);
    net.addRouter("East", "192.168.2.1", 10000, 0);
    view->loadNetwork(net);
    const auto scale = view->transform().m11();
    REQUIRE(scale < 0.3);
    auto* viewport = view->viewport();
    const auto center = viewport->rect().center();
    QWheelEvent wheel(center, viewport->mapToGlobal(center), {}, QPoint(0, 120),
                      Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false);
    QApplication::sendEvent(viewport, &wheel);
    CHECK(view->transform().m11() > scale);
}

TEST_CASE_FIXTURE(WindowRun, "Timed playback pauses, resumes, stops on delivery and resets statistics") {
    auto* speed = window.findChild<QSlider*>();
    REQUIRE(speed);
    speed->setValue(speed->minimum());
    button("Send packets")->click();
    auto* play = button("Play");
    play->click();
    REQUIRE(play->text() == "Pause");
    play->click();
    CHECK(play->text() == "Play");
    CHECK(traffic->text().contains("Scheduled: 1"));
    play->click();
    REQUIRE(QTest::qWaitFor([&] { return !play->isEnabled(); }, 5000));
    CHECK(play->text() == "Play");
    CHECK(traffic->text().contains("Delivered: 1"));
    button("Reset")->click();
    CHECK(traffic->text().contains("Delivered: 0"));
    CHECK_FALSE(button("Step")->isEnabled());
}
